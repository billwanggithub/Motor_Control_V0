# ESP32-S3 馬達 PWM 控制與 RPM 監控系統

## 專案概述

本專案為 **ESP32-S3-DevKitC-1-N16R8** (16MB Flash + 8MB PSRAM) 實作的完整馬達控制系統，提供：

- **PWM 馬達控制**：可變頻率 (10 Hz - 500 kHz) 與責任週期 (0-100%)，具自適應解析度
- **RPM 監控**：使用 MCPWM capture 週邊即時處理轉速計輸入，可設定極對數 (1-12)
- **BLE WiFi 配置**：透過單一藍牙低功耗特徵值進行安全憑證設定
- **Web 儀表板**：互動式 HTML5 控制介面，具即時更新與多語言支援
- **設定持久化**：EEPROM 儲存所有設定參數，包含 WiFi 憑證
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

#### 方式 A：使用 CDC Console（推薦，無需 BLE）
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

#### 方式 B：透過 BLE 設定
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

## 主要功能

### 1. PWM 馬達控制
- **頻率範圍**：10 Hz - 500 kHz
- **責任週期**：0-100%（0.1% 精度）
- **自適應解析度**：
  - ≤ 40 kHz：10-bit (1024 levels)
  - 40-80 kHz：9-bit (512 levels)
  - \> 80 kHz：8-bit (256 levels)
- **特殊處理**：0% 與 100% 責任週期使用 GPIO 直接輸出，確保真正的全關/全開

### 2. RPM 測量
- **硬體計數**：使用 ESP32-S3 MCPWM capture 週邊（CAP0）
- **計時器解析度**：80 MHz APB 時鐘（12.5ns 解析度）
- **極對數**：可設定 1-12 極對數（預設：2）
- **更新速率**：100ms 刷新間隔
- **計算公式**：RPM = (頻率 × 60) / 極對數

### 3. RGB LED 狀態指示
- **藍色慢閃（1 Hz）**：BLE 配置模式，等待憑證
- **黃色快閃（200ms）**：WiFi 連線中
- **綠色恆亮**：WiFi 已連線，系統運作中
- **紅色閃爍（500ms）**：WiFi 斷線
- **亮度控制**：0-255，可透過 Web UI、BLE 或 CDC Console 調整

### 4. Web 儀表板
- **即時 RPM 顯示**：大型數值顯示，色彩編碼
- **PWM 頻率控制**：滑桿、數值輸入、上/下按鈕
- **PWM 責任週期控制**：滑桿、數值輸入、預設按鈕（0%, 25%, 50%, 75%, 100%）
- **RGB LED 控制**：亮度滑桿，即時預覽
- **設定管理**：儲存/載入 EEPROM 設定
- **系統狀態面板**：顯示運作時間、WiFi 狀態、韌體版本、可用記憶體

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

- **頻率**：10,000 Hz (10 kHz)
- **責任週期**：0%
- **極對數**：2
- **最大頻率**：100,000 Hz (100 kHz)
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

## 進階功能

### 多語言支援
- 支援英文（"en"）與簡體中文（"zh-CN"）
- 透過 Web 儀表板設定面板切換
- 語言偏好儲存至 EEPROM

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

- **PWM 解析度**：10-bit（頻率自適應）
- **PWM 範圍**：10 Hz - 500 kHz
- **RPM 解析度**：12.5ns（80 MHz 硬體計時器）
- **RPM 範圍**：0-999,999 RPM
- **Web 更新速率**：1 Hz 即時輪詢
- **記憶體使用**：~67KB RAM (20.5%)
- **Flash 使用**：~1.4 MB（16MB 總容量）
- **WiFi**：802.11 b/g/n（僅 2.4 GHz）
- **BLE 範圍**：標準 Class 2（約 10 公尺）

## 已知限制

- WiFi 僅支援 2.4 GHz（ESP32-S3 硬體限制）
- BLE 通知可能截斷長字串（使用 CDC `ip` 命令或 BLE "IP" 命令取得完整位址）
- WiFi 憑證以明文儲存於 EEPROM - 適合開發/測試，不適合生產環境
- 系統不會在開機時自動連線已儲存的 WiFi - 需手動執行 `wifi connect` 或透過 BLE 配置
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
- 完整 API 文件請參閱專案中的 `CLAUDE.md`
- 硬體原理圖與詳細規格請參閱 ESP32-S3-DevKitC-1 官方文件
- 序列監控器除錯輸出提供完整系統狀態資訊

## 授權

本專案以現狀提供，供教育與開發用途。請根據您的特定需求進行修改與使用。

---

**注意**：本系統設計用於開發和測試環境。生產環境部署前請考慮適當的安全措施，特別是 WiFi 憑證儲存與網路安全性。
