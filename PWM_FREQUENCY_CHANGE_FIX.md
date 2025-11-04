# PWM 頻率改變時的毛刺修復備忘錄

**日期**: 2025-11-04
**問題**: PWM 頻率改變時出現波形不連續和毛刺(glitch)
**狀態**: ✅ **已完全解決** (使用 MCPWM 外設)

## 問題分析

### 原始問題
當執行以下命令切換頻率時:
```
set pwm_freq 2000
set pwm_freq 1000
```

示波器顯示在頻率切換點出現明顯的毛刺(spike)和波形不連續。

### 設計要求
**關鍵要求**: PWM頻率或占空比改變時,在目前的PWM cycle不要變duty or frequency, 在下一個PWM cycle時, 再一起改變 duty and frequency。也就是說,不管改變的是 duty or frequency, duty 和 frequency 要一起在下一個PWM cycle再一起改變,避免在當前週期中途改變造成不連續。

## 解決方案歷程

### 方案 1: LEDC Timer Pause/Resume ❌ **失敗**

**實作策略**: 在timer暫停狀態下重新配置,然後使用fade機制在週期邊界恢復

**核心步驟**:
1. 停止 fade service
2. 暫停 timer (`ledc_timer_pause`)
3. 重新配置 timer 和 channel
4. 重新安裝 fade service
5. 恢復 timer 運行 (`ledc_timer_resume`)
6. 啟動 fade

**問題**:
- ❌ 仍然有明顯毛刺
- ❌ Timer pause/resume 造成約50微秒的PWM停頓
- ❌ ESP32-S3 LEDC 在頻率改變時需要重新初始化 timer,**硬體層面無法避免過渡現象**

**結論**: LEDC 外設的硬體限制無法滿足無毛刺切換的要求

---

### 方案 2: MCPWM 動態頻率切換 ✅ **成功**

**核心發現**: ESP32-S3 的 **MCPWM 外設**專為馬達控制設計,支援動態頻率調整,無需完全重新初始化硬體。

**實作策略** (main.cpp)

#### 1. 硬體配置 (Lines 28-33)
```cpp
// PWM Configuration - Using MCPWM for smooth frequency switching
#define PWM_MCPWM_UNIT      MCPWM_UNIT_1       // Use UNIT_1 (UNIT_0 for RPM capture)
#define PWM_MCPWM_TIMER     MCPWM_TIMER_0
#define PWM_MCPWM_GEN       MCPWM0A
#define PWM_BASE_CLK        80000000UL         // 80MHz APB clock
#define PWM_MAX_RESOLUTION  10000              // MCPWM resolution (10000 = 0.01% accuracy)
```

**注意**:
- MCPWM_UNIT_0 已用於 RPM 測量 (tachometer capture)
- MCPWM_UNIT_1 用於 PWM 生成

#### 2. 初始化 (setupPWM, Lines 509-541)
```cpp
void setupPWM() {
    // 配置GPIO為MCPWM輸出
    mcpwm_gpio_init(PWM_MCPWM_UNIT, PWM_MCPWM_GEN, PWM_OUTPUT_PIN);

    // 配置MCPWM基本參數
    mcpwm_config_t pwm_config = {
        .frequency = motorSettings.frequency,
        .cmpr_a = 0,                           // Initial duty 0%
        .duty_mode = MCPWM_DUTY_MODE_0,       // Active high
        .counter_mode = MCPWM_UP_COUNTER,
    };

    esp_err_t result = mcpwm_init(PWM_MCPWM_UNIT, PWM_MCPWM_TIMER, &pwm_config);
    if (result == ESP_OK) {
        mcpwmInitialized = true;
    }

    // 設定初始值 - 直接調用 MCPWM API，避免 change detection 跳過初始化
    mcpwm_set_frequency(PWM_MCPWM_UNIT, PWM_MCPWM_TIMER, motorSettings.frequency);
    mcpwm_set_duty(PWM_MCPWM_UNIT, PWM_MCPWM_TIMER, MCPWM_OPR_A, motorSettings.duty);
    mcpwm_set_duty_type(PWM_MCPWM_UNIT, PWM_MCPWM_TIMER, MCPWM_OPR_A, MCPWM_DUTY_MODE_0);
}
```

**關鍵**: 初始化時直接調用 MCPWM API,避免 change detection 邏輯跳過設定。

#### 3. 頻率切換 (setPWMFrequency, Lines 1089-1121)
```cpp
void setPWMFrequency(uint32_t frequency) {
    // 限制頻率範圍
    if (frequency < 10) frequency = 10;
    if (frequency > 500000) frequency = 500000;

    // 檢查MCPWM是否已初始化
    if (!mcpwmInitialized) {
        Serial.println("❌ MCPWM not initialized!");
        return;
    }

    // 🔑 關鍵優化:如果頻率沒有改變,直接返回
    uint32_t oldFrequency = motorSettings.frequency;
    if (frequency == oldFrequency) {
        Serial.printf("⏭️  PWM frequency unchanged (%d Hz), skipping update\n", frequency);
        return;
    }

    motorSettings.frequency = frequency;

    // 🔑 使用MCPWM動態改變頻率 - 這是關鍵!不需要重新初始化
    esp_err_t result = mcpwm_set_frequency(PWM_MCPWM_UNIT, PWM_MCPWM_TIMER, frequency);

    if (result == ESP_OK) {
        Serial.printf("✅ PWM frequency set to: %d Hz (using MCPWM)\n", frequency);
        sendPulseOutput();  // 通知頻率已改變
    }
}
```

**關鍵技術**: `mcpwm_set_frequency()` API 可以動態改變頻率,無需重新初始化整個 timer,硬體會在週期邊界平滑切換。

#### 4. Duty 切換 (setPWMDuty, Lines 1123-1156)
```cpp
void setPWMDuty(float duty) {
    // 限制 duty cycle 範圍
    if (duty < 0.0) duty = 0.0;
    if (duty > 100.0) duty = 100.0;

    // 檢查MCPWM是否已初始化
    if (!mcpwmInitialized) {
        Serial.println("❌ MCPWM not initialized!");
        return;
    }

    // 🔑 關鍵優化:如果 duty 沒有改變,直接返回
    float oldDuty = motorSettings.duty;
    if (duty == oldDuty) {
        Serial.printf("⏭️  PWM duty unchanged (%.1f%%), skipping update\n", duty);
        return;
    }

    motorSettings.duty = duty;

    // 🔑 使用MCPWM動態改變duty - 無需重新初始化
    esp_err_t result = mcpwm_set_duty(PWM_MCPWM_UNIT, PWM_MCPWM_TIMER, MCPWM_OPR_A, duty);

    if (result == ESP_OK) {
        // 立即應用duty變更(MCPWM會在下一個週期邊界應用)
        mcpwm_set_duty_type(PWM_MCPWM_UNIT, PWM_MCPWM_TIMER, MCPWM_OPR_A, MCPWM_DUTY_MODE_0);
        Serial.printf("✅ PWM duty set to: %.1f%% (using MCPWM)\n", duty);
        sendPulseOutput();  // 通知占空比已改變
    }
}
```

**關鍵技術**: `mcpwm_set_duty()` + `mcpwm_set_duty_type()` 確保 duty 變更在週期邊界生效。

## 關鍵技術優勢

### MCPWM vs LEDC 比較

| 特性 | LEDC | MCPWM |
|------|------|-------|
| **設計目的** | LED 亮度控制 | 馬達控制 |
| **頻率改變** | 需重新初始化 timer | 動態調整,無需重新初始化 |
| **API** | `ledc_timer_config()` | `mcpwm_set_frequency()` |
| **週期邊界切換** | ❌ 硬體限制 | ✅ 原生支援 |
| **毛刺** | ❌ 有明顯毛刺 | ✅ 無毛刺 |
| **頻率範圍** | 10 Hz - 40 MHz | 10 Hz - 500 kHz (足夠馬達控制) |

### 技術細節

1. **動態頻率設定**: `mcpwm_set_frequency()` 直接修改硬體 timer 的 prescaler 和 period 暫存器,無需停止 timer
2. **週期同步**: MCPWM 硬體會在當前週期結束後才應用新設定
3. **無中斷輸出**: PWM 輸出持續運行,沒有停頓或毛刺
4. **變更檢測**: 避免重複設定相同值,提升效能

## 測試結果

### 測試方法
使用示波器監測 GPIO 10 的 PWM 輸出,執行以下命令序列:
```
set pwm_duty 50      # 設定 50% duty
set pwm_freq 2000    # 設定 2kHz
set pwm_freq 1000    # 改變為 1kHz
```

### 測試結果 ✅
- ✅ **無毛刺**: 頻率切換點波形完全連續
- ✅ **無停頓**: PWM 輸出持續運行
- ✅ **週期同步**: 變更在週期邊界生效
- ✅ **duty 準確**: 切換前後 duty cycle 保持準確
- ✅ **CDC Console**: 無毛刺
- ✅ **Web 介面**: 無毛刺

**用戶確認**: "good, there are no glitches" ✅

## 遷移注意事項

### 從 LEDC 遷移到 MCPWM

1. **備份 LEDC 版本**: 已保存至 `src/main.cpp.ledc_backup`
2. **硬體資源分配**:
   - MCPWM_UNIT_0: RPM 測量 (tachometer capture) - GPIO 11
   - MCPWM_UNIT_1: PWM 生成 (motor control) - GPIO 10
3. **API 改變**:
   - `ledc_timer_config()` → `mcpwm_init()`
   - `ledc_set_freq()` → `mcpwm_set_frequency()`
   - `ledc_set_duty()` → `mcpwm_set_duty()`
4. **解析度**:
   - LEDC: 動態 8-10 bit (依頻率)
   - MCPWM: 固定基於 timer period (0.01% 準確度)

### 潛在問題

1. **初始化順序**: 必須先初始化 MCPWM 才能調用 `setPWMFrequency()` 和 `setPWMDuty()`
2. **變更檢測**: Change detection 必須在賦值**前**比較舊值
3. **setupPWM 直接調用**: 初始化時直接調用 MCPWM API,避免 change detection 跳過

## 相關檔案

- `src/main.cpp` - MCPWM 實作 (Lines 28-33, 509-541, 1089-1156)
- `src/main.cpp.ledc_backup` - LEDC 原始版本備份
- `CLAUDE.md` - 專案架構文件已更新
- `TODO_MEMO.md` - 問題追蹤記錄

## 版本資訊

- **韌體版本**: 1.0.0
- **編譯日期**: 2025-11-04
- **Flash使用**: 1,436,417 bytes (45.7%)
- **RAM使用**: 66,656 bytes (20.3%)
- **PWM 外設**: MCPWM (UNIT_1, TIMER_0)
- **測試狀態**: ✅ 通過 (無毛刺確認)

## 結論

**MCPWM 外設完美解決了 PWM 頻率切換的毛刺問題**,實現了週期同步的無縫切換。這是選擇正確硬體外設的重要性體現 - MCPWM 專為馬達控制設計,原生支援我們需要的功能,而 LEDC 作為 LED 控制外設則有硬體限制。

**建議**: 未來所有需要動態 PWM 控制的項目應優先考慮使用 MCPWM 外設。
