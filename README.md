# ESP32-S3 馬達 PWM 控制與 RPM 監控系統

## 專案概述

本專案為 **ESP32-S3-DevKitC-1-N16R8** (16MB Flash + 8MB PSRAM) 實作的完整馬達控制系統，提供：

- **✨ PWM 馬達控制**：使用 MCPWM 週邊實現可變頻率 (10 Hz - 500 kHz) 與責任週期 (0-100%)，**無毛刺頻率切換**（已通過示波器驗證）
- **RPM 監控**：使用 MCPWM capture 週邊即時處理轉速計輸入，可設定極對數 (1-12)
- **🌐 WiFi AP 熱點模式**：可作為獨立熱點供手機直接連接，**Captive Portal 自動彈出控制界面**（無需輸入 IP）
- **BLE WiFi 配置**：透過單一藍牙低功耗特徵值進行安全憑證設定
- **Web 儀表板**：互動式 HTML5 控制介面，具即時更新與多語言支援
- **設定持久化**：EEPROM 儲存所有設定參數，包含 WiFi 憑證與 AP 模式設定
- **USB-CDC 支援**：直接透過 USB 進行序列通訊，無需 UART 晶片
- **RGB LED 狀態指示**：WS2812 RGB LED 顯示系統狀態，可調亮度
- **CDC Console**：完整的序列命令列介面，可獨立於 BLE 運作

## 硬體配置

### 開發板規格
- **型號**：ESP32-S3-DevKitC-1-N16R8
- **Flash**：16MB
- **PSRAM**：8MB (OPI Octal SPI)
- **CPU**：雙核心 Xtensa LX7 @ 240 MHz
- **RAM**：512KB SRAM

### 腳位配置
- **PWM 輸出**：GPIO 10（馬達驅動器控制）
- **RPM 輸入**：GPIO 11（轉速計/編碼器輸入，MCPWM CAP0）
- **RGB 狀態 LED**：GPIO 48（WS2812 內建 LED）
- **USB 序列埠**：GPIO 19-20（USB D-/D+，CDC 模式）

### 連接方式
```
ESP32-S3-DevKitC-1-N16R8
├── GPIO 10 → 馬達驅動器 PWM 輸入
├── GPIO 11 → 轉速計訊號輸入（霍爾感測器/編碼器，3.3V 相容）
├── GPIO 48 → RGB LED (WS2812，內建)
├── USB     → 電腦 (CDC 序列埠 + 電源)
├── 3.3V    → 感測器電源（如需要）
└── GND     → 共地
```

**注意事項**：
- GPIO 19-20 保留給 USB 功能使用
- 避免使用 GPIO 0, 3, 45, 46（strapping pins）
- 轉速計訊號必須為 3.3V 相容

## 快速開始

### 1. 軟體安裝
```bash
# 建置專案
pio run

# 上傳韌體至 ESP32-S3（必須先執行）
pio run --target upload

# 上傳檔案系統（Web 介面檔案）至 SPIFFS（必須在韌體之後）
pio run --target uploadfs

# 監控序列輸出以進行除錯
pio device monitor --baud 115200

# 完整部署順序（依序執行）
pio run --target upload && pio run --target uploadfs && pio device monitor --baud 115200
```

**重要**：
- 務必先上傳韌體，再上傳檔案系統
- 首次上傳可能需要按住 BOOT 按鈕進入下載模式
- 序列埠設定於 `platformio.ini` 中的 `upload_port`（預設 COM24）

### 2. 初始設定

#### 方式 A：使用 WiFi AP 熱點模式（最簡單，無需路由器）

系統預設啟用 AP 熱點模式，可直接使用：

1. **ESP32 開機後自動啟動熱點**
   - 熱點名稱：`ESP32_Motor_Control`
   - 密碼：`12345678`
   - IP 位址：`192.168.4.1`

2. **手機連接熱點**
   - 搜尋並連接 WiFi `ESP32_Motor_Control`
   - 輸入密碼 `12345678`

3. **自動彈出控制界面**（Captive Portal）
   - Android/iOS 會自動顯示「需要登入網路」通知
   - 點擊通知即可開啟控制界面
   - **或**手動訪問：`http://192.168.4.1`
   - **或**訪問任意網址（如 `google.com`），會自動重定向

4. **開始使用**
   - 無需任何配置，立即可用！
   - 適合現場測試、工廠調試、獨立運作

**提示**：AP 模式可透過 Settings 頁面、CDC Console 或 BLE 命令關閉/開啟。

---

#### 方式 B：使用 CDC Console（推薦，連接到現有 WiFi 網路）
```bash
# 1. 開啟序列監控器（115200 baud）
pio device monitor --baud 115200

# 2. 設定 WiFi 憑證
set wifi_ssid YourSSID
set wifi_password YourPassword
save                    # 儲存至 EEPROM

# 3. 連線 WiFi 並啟動 Web 伺服器
wifi connect            # 使用已儲存的憑證連線
ip                      # 顯示 IP 位址
start_web               # 啟動 Web 伺服器

# 4. 在瀏覽器中存取顯示的 IP 位址
```

**可用命令**：
- `help` - 顯示所有可用命令
- `status` / `show` - 顯示完整系統設定
- `set <param> <value>` - 修改設定（pwm_freq, pwm_duty, led_brightness, pole_pairs, wifi_ssid, wifi_password 等）
- `save` / `load` / `reset` - 設定管理
- `wifi connect` - 連接至已儲存的 WiFi
- `ip` - 顯示網路資訊
- `start_web` - 啟動 Web 伺服器
- `ap on/off/status` - 控制 AP 熱點模式

#### 方式 C：透過 BLE 設定
1. ESP32-S3 開機（BLE 自動啟動）
2. 使用 BLE 應用程式（推薦 nRF Connect）連接至 "GMT_Motor_BLE"
3. 啟用特徵值 `6e400002-b5a3-f393-e0a9-e50e24dcca9e` 的通知
4. 傳送 WiFi 憑證：`"YourSSID:YourPassword"`
5. 監控連線狀態通知
6. 傳送啟動命令：`"START_WEB"`
7. 在瀏覽器中存取顯示的 IP 位址

**BLE 命令**：
- `"ssid:password"` - 提供 WiFi 憑證
- `"START_WEB"` - 啟動 Web 伺服器
- `"IP"` - 查詢完整 IP 位址（避免截斷）
- `"VER"` - 查詢韌體版本
- `"LED:value"` - 設定 RGB LED 亮度（0-255）
- `"AP:ON"` - 啟動 AP 熱點模式
- `"AP:OFF"` - 關閉 AP 熱點模式
- `"AP:STATUS"` - 查詢 AP 模式狀態

## 主要功能

### 1. PWM 馬達控制
- **硬體外設**：ESP32-S3 **MCPWM (Motor Control PWM)** 週邊 - 專為馬達控制設計
- **頻率範圍**：10 Hz - 500 kHz
- **責任週期**：0-100%（0.01% 精度）
- **解析度**：基於 MCPWM timer，提供 0.01% duty cycle 準確度
- **✨ 無毛刺頻率切換**：
  - 使用 `mcpwm_set_frequency()` API 動態調整頻率，無需重新初始化 timer
  - 硬體自動在 PWM 週期邊界應用變更
  - **已通過示波器驗證** - 頻率切換時波形完全連續，無 spike 或不連續現象
- **週期同步更新**：MCPWM 硬體確保所有參數變更發生在週期邊界
- **變更檢測**：智能檢測參數變化，自動跳過未變更的設定，避免不必要的硬體重新配置
- **技術優勢**：相較於 LEDC（LED 控制外設），MCPWM 專為馬達控制設計，支援動態頻率調整而無硬體限制

### 2. RPM 測量
- **硬體計數**：使用 ESP32-S3 MCPWM capture 週邊（CAP0）
- **計時器解析度**：80 MHz APB 時鐘（12.5ns 解析度）
- **捕獲機制**：中斷驅動（ISR）處理上升緣捕獲事件
- **極對數**：可設定 1-12 極對數（預設：2）
- **更新速率**：100ms 刷新間隔
- **計算公式**：RPM = (頻率 × 60) / 極對數
- **逾時處理**：訊號消失超過 1 秒自動將 RPM 設為 0

### 3. WiFi AP 熱點模式 + Captive Portal

本系統支援獨立運作，無需外部路由器：

#### **AP 模式規格**
- **熱點名稱（SSID）**：`ESP32_Motor_Control`
- **密碼**：`12345678`（最少 8 個字元）
- **IP 位址**：`192.168.4.1`（固定）
- **DHCP 範圍**：`192.168.4.2` - `192.168.4.5`（最多 4 個設備）
- **預設狀態**：開機自動啟動（可在 Settings 頁面關閉）

#### **Captive Portal（自動彈出）**
當手機連接到 ESP32 熱點後：
- ✅ **Android**：自動顯示「需要登入網路」通知
- ✅ **iOS/iPadOS**：自動彈出登入頁面
- ✅ **Windows**：可能顯示「需要執行其他操作」通知
- 📱 點擊通知即可開啟控制界面，**無需記憶或輸入 IP 位址**

#### **DNS 重定向**
- 系統內建 DNS 伺服器，攔截所有網域查詢
- 訪問任意網址（如 `google.com`）會自動重定向到控制界面
- 確保在沒有網際網路的環境下也能順利訪問

#### **AP+STA 雙模式**
- 可同時啟用 AP 模式並連接到路由器
- 提供兩個 IP 位址：
  - AP 模式：`192.168.4.1`（透過熱點訪問）
  - STA 模式：路由器分配的 IP（透過區域網路訪問）

#### **控制 AP 模式**
透過三種方式控制：

**CDC Console**：
```bash
ap status    # 查看 AP 狀態
ap on        # 啟動 AP 模式
ap off       # 關閉 AP 模式
save         # 儲存設定到 EEPROM
```

**BLE 命令**：
- `AP:ON` - 啟動
- `AP:OFF` - 關閉
- `AP:STATUS` - 查詢狀態

**Web UI**：
- 在 Settings 頁面勾選「啟用 AP 熱點模式」
- 點擊「應用設置」和「保存到 EEPROM」

#### **使用場景**
- 🏭 **工廠測試**：無需配置路由器，即插即用
- 🔧 **現場維護**：在沒有 WiFi 的環境中直接控制
- 📊 **產品展示**：快速展示功能，無需網路環境
- 🏠 **家庭使用**：作為獨立設備運作

**詳細技術文檔**：請參閱 `AP_MODE_CAPTIVE_PORTAL_MEMO.md`

---

### 4. RGB LED 狀態指示
- **藍色慢閃（1 Hz）**：BLE 配置模式，等待憑證
- **黃色快閃（200ms）**：WiFi 連線中
- **綠色恆亮**：WiFi 已連線，系統運作中
- **紅色閃爍（500ms）**：WiFi 斷線
- **亮度控制**：0-255，可透過 Web UI、BLE 或 CDC Console 調整

### 5. Web 儀表板
- **即時 RPM 顯示**：大型數值顯示，色彩編碼
- **PWM 頻率控制**：滑桿、數值輸入、上/下按鈕
- **PWM 責任週期控制**：滑桿、數值輸入、預設按鈕（0%, 25%, 50%, 75%, 100%）
- **RGB LED 控制**：亮度滑桿，即時預覽
- **設定管理**：儲存/載入 EEPROM 設定
- **系統狀態面板**：顯示運作時間、WiFi 狀態、韌體版本、可用記憶體
- **多語言支援**：英文 / 簡體中文切換，設定持久化至 EEPROM
- **雙頁面架構**：主控制台（控制）+ 系統設置（配置）

## API 端點

### 核心 API
- **GET `/api/status`** - 完整系統狀態
- **POST `/api/pwm`** - 設定 PWM 參數（frequency, duty）
- **GET `/api/rpm`** - 目前 RPM 讀數
- **POST `/api/pole-pairs`** - 設定極對數（1-12）
- **GET/POST `/api/led-brightness`** - LED 亮度控制（0-255）
- **POST `/api/save`** - 儲存設定至 EEPROM
- **POST `/api/load`** - 從 EEPROM 載入設定
- **GET/POST `/api/config`** - UI 自訂設定

### API 回應格式
所有 API 使用一致的 JSON 回應格式：
```json
{
  "success": true,
  "message": "操作說明"
}
```

## 預設設定

### PWM 與 RPM 設定
- **頻率**：10,000 Hz (10 kHz)
- **責任週期**：0%
- **極對數**：2
- **最大頻率**：100,000 Hz (100 kHz)

### WiFi AP 模式設定
- **AP 模式**：預設啟用（開機自動啟動）
- **熱點名稱（SSID）**：`ESP32_Motor_Control`
- **密碼**：`12345678`
- **IP 位址**：`192.168.4.1`
- **DHCP 範圍**：`192.168.4.2` - `192.168.4.5`

### UI 與系統設定
- **RGB LED 亮度**：25 (0-255)
- **標題**："GMT Motor Control"
- **副標題**："PWM Control & RPM Monitor"
- **BLE 裝置名稱**："GMT_Motor_BLE"
- **語言**："zh-CN"（簡體中文）

## 故障排除

### 常見問題快速解決

**1. WiFi 連線問題**
- 使用 `status` 命令檢查已儲存的憑證
- 確保 WiFi 網路為 2.4 GHz（ESP32-S3 不支援 5 GHz）
- 使用 `wifi connect` 重試連線

**2. Web 介面無法載入**
- 確認已執行 `pio run --target uploadfs` 上傳檔案系統
- 檢查是否已傳送 `"START_WEB"` 命令（BLE）或執行 `start_web`（CDC Console）
- 使用 `ip` 命令驗證 IP 位址

**3. RPM 讀數為 0 或不準確**
- 檢查轉速計訊號連接至 GPIO 11
- 驗證極對數設定是否符合馬達規格
- 確保轉速計訊號為 3.3V 相容

**4. BLE 無法連接或通知無效**
- 確保在特徵值上啟用通知（nRF Connect：點擊通知圖示）
- 重新啟動 ESP32-S3 或重新連線 BLE
- 檢查序列監控器的 BLE 初始化訊息

**5. CDC Console 命令無法運作**
- 確認序列監控器設為 115200 baud
- 確保序列監控器傳送換行字元
- 上傳韌體後可能需要重新連線序列埠

**6. LED 亮度無法變更**
- 透過多個介面測試（Web UI、BLE、CDC Console）
- 監控序列輸出的 💡 LED 亮度事件
- 使用 `save` 命令確保設定持久化

**7. PWM 輸出不正確**
- 檢查馬達驅動器連接至 GPIO 10
- 測試 0%、50%、100% 責任週期
- 監控序列輸出的錯誤訊息

**8. AP 模式問題**

**問題：無法連接到 AP 熱點**
- 確認密碼為 `12345678`
- 確保手機支援 2.4GHz WiFi（ESP32 不支援 5GHz）
- 檢查序列輸出是否顯示「AP Mode Started Successfully」
- 嘗試重啟 ESP32 或使用 `ap off` → `ap on` 重新啟動

**問題：已連接但無法訪問網頁**
- 關閉手機的行動數據（Android 可能自動切換網路）
- 確認手機 IP 位址為 `192.168.4.x`（在 WiFi 設定中檢查）
- 直接訪問 `http://192.168.4.1`
- 嘗試訪問任意網址（如 `google.com`），應該會自動重定向

**問題：Captive Portal 沒有自動彈出**
- 這是正常現象，不同手機品牌/版本行為不同
- 解決方法 1：在瀏覽器中訪問任意網址（如 `google.com`）
- 解決方法 2：直接訪問 `http://192.168.4.1`
- 解決方法 3：在 WiFi 設定中選擇「忘記網路」，重新連接
- 即使沒有自動彈出，功能完全正常，只需手動訪問即可

**問題：AP 模式耗電太多**
- 在 Settings 頁面關閉「啟用 AP 熱點模式」
- 或使用 CDC Console：`ap off` → `save`
- 只在需要時手動啟動：`ap on`

**問題：想同時使用 AP 和連接路由器（AP+STA 模式）**
- 保持 AP 模式開啟
- 透過 BLE 或 CDC Console 提供 WiFi 憑證並連接
- 系統會自動切換為 AP+STA 雙模式
- 此時可透過兩個 IP 訪問：`192.168.4.1`（AP）和路由器分配的 IP（STA）

### 序列監控器除錯

系統透過序列介面（115200 baud）提供完整日誌，包含以下 emoji 標記：
- 🔵 BLE 事件
- 🌐 Web 伺服器事件
- 📡 WiFi 事件
- 💡 LED 亮度事件
- ✅ 成功操作
- ❌ 錯誤條件

**重要除錯訊息**：
- `✅ BLE Provisioning started successfully` - BLE 已就緒
- `✅ WiFi connected successfully!` - WiFi 連線成功
- `✅ Web server is now running!` - 儀表板可存取
- `✅ Settings saved` - 設定已儲存
- `✅ Settings loaded` - 設定已載入

## 系統狀態機

系統透過 4 個明確狀態運作：

1. **SYSTEM_BLE_PROVISIONING**（BLE 配置模式）
   - RGB LED：藍色慢閃（1 Hz）
   - 等待 WiFi 憑證（透過 BLE 或 CDC Console）

2. **SYSTEM_WIFI_CONNECTING**（WiFi 連線中）
   - RGB LED：黃色快閃（200ms）
   - 嘗試連線（30 秒逾時）

3. **SYSTEM_WIFI_CONNECTED**（WiFi 已連線）
   - 等待 `"START_WEB"` 命令或 `start_web` 指令
   - BLE 保持啟用

4. **SYSTEM_RUNNING**（完全運作）
   - RGB LED：綠色恆亮（已連線）或紅色閃爍（斷線）
   - Web 伺服器運作中
   - BLE 與 WiFi 並存

## 技術架構

### PWM 週期同步更新機制

系統使用 ESP32-S3 的 **MCPWM 週邊**來實現無毛刺的 PWM 控制：

```cpp
// MCPWM 頻率切換 - 動態調整，無需重新初始化
mcpwm_set_frequency(PWM_MCPWM_UNIT, PWM_MCPWM_TIMER, frequency);

// MCPWM duty 切換 - 在週期邊界應用
mcpwm_set_duty(PWM_MCPWM_UNIT, PWM_MCPWM_TIMER, MCPWM_OPR_A, duty);
mcpwm_set_duty_type(PWM_MCPWM_UNIT, PWM_MCPWM_TIMER, MCPWM_OPR_A, MCPWM_DUTY_MODE_0);
```

**為什麼使用 MCPWM 而非 LEDC**：

| 特性 | LEDC | MCPWM |
|------|------|-------|
| **設計目的** | LED 亮度控制 | 馬達控制 |
| **頻率改變** | 需重新初始化 timer | 動態調整，無需重新初始化 |
| **週期邊界切換** | ❌ 硬體限制 | ✅ 原生支援 |
| **毛刺** | ❌ 頻率切換時有毛刺 | ✅ 完全無毛刺 |

**關鍵優勢**：
- `mcpwm_set_frequency()` 直接修改硬體 timer 暫存器，無需停止 PWM
- MCPWM 硬體自動在當前週期結束後才應用新設定
- PWM 輸出持續運行，無中斷或毛刺
- 最大更新延遲為一個 PWM 週期（例如 10kHz 時為 0.1ms）
- **已通過示波器驗證** - 頻率從 2kHz 切換至 1kHz 時波形完全連續

### 變更檢測機制

系統實現智能變更檢測，避免不必要的硬體操作：

```cpp
// 保存舊值，比較後再更新
uint32_t oldFrequency = motorSettings.frequency;
if (frequency == oldFrequency) {
    return;  // 跳過未變更的值
}
motorSettings.frequency = frequency;  // 確認變更後才更新
```

**重要**：比較必須在賦值**之前**進行，否則會永遠跳過更新。

這對於 Web 介面控制特別重要，因為介面每次更新都會傳送所有參數。變更檢測避免了不必要的硬體操作，提升效能。

### BLE 與 WiFi 共存

系統設計允許 BLE 與 WiFi 同時運作：
- BLE 在 SYSTEM_WIFI_CONNECTED 和 SYSTEM_RUNNING 狀態下保持啟用
- 這允許接收 `"START_WEB"` 命令及未來的 BLE 命令
- 不會在 WiFi 連線後呼叫 `bleProvisioning.end()` 或 `BLEDevice::deinit()`

### 中斷服務常式（ISR）設計

系統使用硬體週邊的 ISR：
- **MCPWM Capture ISR**：處理 RPM 測量的上升緣捕獲事件（GPIO 11）
- **MCPWM PWM 生成**：硬體自動處理 PWM 輸出，無需 ISR（GPIO 10）
- 所有 ISR 都配置為共享中斷旗標，避免與 BLE/WiFi 衝突

**資源分配**：
- MCPWM_UNIT_0：RPM capture（tachometer input）
- MCPWM_UNIT_1：PWM generation（motor control output）

### 檔案系統結構

```
FW/
├── src/
│   ├── main.cpp                      # 主應用程式邏輯、狀態機、MCPWM PWM/RPM、Web 伺服器
│   ├── main.cpp.ledc_backup          # LEDC 版本備份（有毛刺問題，已棄用）
│   └── ble_provisioning.cpp          # BLE 配置實現
├── include/
│   └── ble_provisioning.h            # BLE 配置標頭檔
├── data/
│   ├── index.html                    # 主控制台頁面（上傳至 SPIFFS）
│   └── settings.html                 # 系統設置頁面（上傳至 SPIFFS）
├── platformio.ini                    # 建置配置
├── CLAUDE.md                         # 開發指南（給 Claude Code 使用）
├── PWM_FREQUENCY_CHANGE_FIX.md       # PWM 毛刺修復技術文檔（MCPWM 解決方案）
├── LANGUAGE_FIX_MEMO.md              # 語言持久化修復技術文檔（2025-11-04）
├── TODO_MEMO.md                      # 開發記錄與問題追蹤
└── README.md                         # 使用者文件（本檔案）
```

**技術文檔**：
- `PWM_FREQUENCY_CHANGE_FIX.md` - 詳細記錄 PWM 毛刺問題的解決過程，包含 LEDC vs MCPWM 比較、測試結果與實作細節

### ESP32-S3 特定功能

本專案充分利用 ESP32-S3-DevKitC-1-N16R8 的硬體特性：

**USB-CDC 原生支援**：
- GPIO 19-20 專用於 USB D-/D+
- 無需外部 UART 晶片即可進行序列通訊
- 韌體上傳後序列埠可能會斷線/重新連線

**雙核心處理**：
- Core 0：協定 CPU（WiFi/BLE 堆疊）
- Core 1：應用程式 CPU（主程式碼）

**大容量儲存**：
- 16MB Flash：應用程式（~1.4MB）+ SPIFFS（~1.5MB）+ 預留空間（~13MB）可用於 OTA、資料記錄等
- 8MB PSRAM（OPI Octal SPI）：適合大型緩衝區、JSON 解析、影像處理

**首次上傳注意事項**：
- 可能需要按住 BOOT 按鈕進入下載模式
- 上傳完成後按 RESET 按鈕重新啟動

## 進階功能

### 多語言支援（Updated 2025-11-04）
- 支援英文（"en"）與簡體中文（"zh-CN"）
- **語言設定位置**：僅在主控制台頁面提供語言選擇器
- **設定頁面自動同步**：語言變更會自動同步到設定頁面
- **持久化儲存**：語言偏好自動儲存至 EEPROM
- **開機自動載入**：重新開機後自動恢復上次選擇的語言
- **頁面刷新保持**：重新整理頁面不會重置語言設定

### 可自訂介面
- 儀表板標題與副標題（最多 50 字元）
- BLE 裝置名稱（最多 30 字元）
- 責任週期步進值：0.1%, 1%, 5%, 10%
- 頻率步進值：1 Hz, 10 Hz, 100 Hz, 1000 Hz

### 設定持久化
- 所有設定儲存至 EEPROM（包含 WiFi 憑證）
- 開機時自動載入設定
- 支援重設為出廠預設值

## 效能規格

- **PWM 外設**：MCPWM (Motor Control PWM) - 專為馬達控制設計
- **PWM 解析度**：0.01% duty cycle 準確度（MCPWM timer-based）
- **PWM 範圍**：10 Hz - 500 kHz
- **PWM 頻率切換**：✨ **無毛刺** - 已通過示波器驗證
- **RPM 外設**：MCPWM Capture（CAP0）
- **RPM 解析度**：12.5ns（80 MHz 硬體計時器）
- **RPM 範圍**：0-999,999 RPM
- **Web 更新速率**：1 Hz 即時輪詢
- **記憶體使用**：~67KB RAM (20.3%)
- **Flash 使用**：~1.44 MB（16MB 總容量）
- **WiFi**：802.11 b/g/n（僅 2.4 GHz）
- **BLE 範圍**：標準 Class 2（約 10 公尺）

## 已知限制

### WiFi 相關
- WiFi 僅支援 2.4 GHz（ESP32-S3 硬體限制）
- BLE 通知可能截斷長字串（使用 CDC `ip` 命令或 BLE "IP" 命令取得完整位址）
- WiFi 憑證以明文儲存於 EEPROM - 適合開發/測試，不適合生產環境
- 系統不會在開機時自動連線已儲存的 WiFi - 需手動執行 `wifi connect` 或透過 BLE 配置

### AP 模式限制
- AP 熱點名稱（SSID）和密碼在韌體中固定，無法透過 UI 修改（需修改程式碼重新編譯）
- 最多同時支援 4 個設備連接
- Web 介面沒有身份驗證/授權機制
- 僅支援 HTTP（無 HTTPS 加密）
- Captive Portal 自動彈出的可靠性因設備/作業系統版本而異
- AP 模式會增加功耗（約 2-3KB RAM 額外開銷）

### 硬體限制
- 最大 PWM 頻率取決於所需解析度（取捨關係）
- RPM 測量需要 3.3V 相容的轉速計訊號
- PSRAM 比內部 SRAM 慢（~40 MB/s vs ~200 MB/s）- 適合大型緩衝區使用

## 安全考量

1. **馬達額定值**：確保馬達驅動器可處理所需的 PWM 頻率
2. **電源供應**：驗證馬達與 ESP32-S3 有足夠的電流容量
3. **訊號位準**：確認轉速計輸出 3.3V 相容訊號
4. **接地**：維持所有元件間適當的接地連接
5. **散熱**：在高責任週期時監控馬達驅動器溫度
6. **WiFi 安全性**：WiFi 憑證以明文儲存 - 僅用於開發/測試環境

## 技術支援

### BLE 配置協定詳細資訊
- **Service UUID**: `6e400001-b5a3-f393-e0a9-e50e24dcca9e`
- **Control Characteristic**: `6e400002-b5a3-f393-e0a9-e50e24dcca9e`

### 開發資源
- **CLAUDE.md** - 完整開發指南與 API 文件（給 Claude Code 使用）
- **PWM_FREQUENCY_CHANGE_FIX.md** - PWM 毛刺問題解決方案技術文檔（MCPWM 實作詳解）
- **LANGUAGE_FIX_MEMO.md** - 語言持久化修復技術文檔（2025-11-04）
- **AP_MODE_CAPTIVE_PORTAL_MEMO.md** - WiFi AP 模式與 Captive Portal 完整技術文檔（2025-11-05）
- **TODO_MEMO.md** - 開發記錄、問題追蹤與解決方案歷程
- 硬體原理圖與詳細規格請參閱 ESP32-S3-DevKitC-1 官方文件
- 序列監控器除錯輸出提供完整系統狀態資訊

## 授權

本專案以現狀提供，供教育與開發用途。請根據您的特定需求進行修改與使用。

---

**注意**：本系統設計用於開發和測試環境。生產環境部署前請考慮適當的安全措施，特別是 WiFi 憑證儲存與網路安全性。
