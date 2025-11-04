# TODO

[X] Move rolling rpm update rate to setting. don't expose to user

[X] Move setting and status stuff on web server to second page. The data between tow pages must be synchronized.

[] The setting page can edit, save and load all setting items.

[] Add bootloader and OTA from BLE APP

[] It is possible to implement USB CDC+ "Custom HID" with 64 bytes report

[X] add default power on pwm duty ,frequency and poles to setting and load after power on. 

[X] try to connect to wifi and start web server if the setting of wifi ssid and password is not empty and set

[] When the auto wifi connect and start web server is not correct, try to set ESP32 at AP mode to let user to connect from direct wifi.

[] add a GPIO pin to send a pulse when changing pwm frequency or duty

---

# MEMO - 重要問題記錄

## 2025-11-04: PWM 毛刺問題完全解決

### 問題描述
PWM 頻率或占空比改變時出現嚴重毛刺和不連續現象,特別是從 Web 介面控制時更為明顯。CDC Console 控制則無此問題。

### 問題根源
1. **複雜的狀態切換邏輯**:原實現在頻率/duty 改變時會停止 PWM、切換到 GPIO 模式、等待週期等複雜操作,造成波形不連續。

2. **Web 介面總是發送全部參數**:`data/index.html` 的 `updatePWM()` 函數(第 1614-1615 行)總是同時發送 `frequency` 和 `duty` 參數,即使用戶只想改變 duty。這導致伺服器端會連續調用:
   - `setPWMFrequency()` - 重新配置 LEDC timer/channel (即使頻率未變!)
   - `setPWMDuty()` - 設定 duty

   **關鍵發現**: CDC Console 只發送改變的參數,所以無毛刺問題。

### 解決方案
**三個關鍵修復** (src/main.cpp):

1. **添加智能變更檢測**:
   - `setPWMFrequency()` (第 1097-1101 行): 如果頻率未變,直接返回,跳過硬體重新配置
   - `setPWMDuty()` (第 1193-1197 行): 如果 duty 未變,直接返回,跳過硬體操作

2. **簡化 PWM 控制邏輯**:
   - ❌ 移除:停止 PWM、`delayMicroseconds()` 阻塞等待、GPIO 模式切換
   - ✅ 統一使用 **LEDC fade service** 週期同步更新:
     ```cpp
     ledc_set_fade_with_time(PWM_MODE, PWM_CHANNEL, dutyValue, 0);  // fade_time=0 = 下一個週期立即切換
     ledc_fade_start(PWM_MODE, PWM_CHANNEL, LEDC_FADE_NO_WAIT);
     ```

3. **頻率改變時的處理**:
   - 直接重新配置 timer,不停止 PWM
   - 使用 fade service 設定當前 duty(週期同步)

### 技術要點
- **LEDC fade service** (`fade_time=0`) 是實現週期同步更新的正確方法,確保 PWM 更新只在週期邊界發生
- 不需要額外的停止、等待、模式切換等複雜操作
- 變更檢測避免了不必要的硬體重新配置,特別重要於 Web 介面場景

### 測試驗證
- ✅ CDC Console 改變 duty/frequency: 無毛刺
- ✅ Web 介面改變 duty: 無毛刺(之前有嚴重毛刺)
- ✅ Web 介面改變 frequency: 無毛刺

### 參考代碼位置
- `setPWMFrequency()`: src/main.cpp:1093-1186
- `setPWMDuty()`: src/main.cpp:1188-1224
- Web 介面: data/index.html:1608-1638