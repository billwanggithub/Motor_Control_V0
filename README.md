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
- **韌體版本管理**：透過 BLE、Web API 與序列埠查詢韌體版本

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

## 軟體功能

### 1. 馬達控制系統
- **PWM 產生**：使用 ESP32-S3 LEDC 週邊進行精確控制
- **頻率範圍**：10 Hz 至 500 kHz，可即時調整
- **責任週期**：0-100%，0.1% 精度
- **特殊處理**：0% 與 100% 責任週期使用 GPIO 直接輸出，確保真正的全關/全開
- **自適應解析度**：
  - ≤ 40 kHz：10-bit (1024 levels)
  - 40-80 kHz：9-bit (512 levels)
  - \> 80 kHz：8-bit (256 levels)
- **即時回應**：設定立即生效

### 2. RPM 測量
- **硬體計數**：使用 ESP32-S3 **MCPWM capture 週邊**（CAP0）
- **計時器**：80 MHz APB 時鐘硬體計時器（12.5ns 解析度）
- **極對數**：可設定 1-12 極對數以精確計算 RPM（預設：2）
- **更新速率**：100ms 刷新間隔，提供平滑讀值
- **計算公式**：RPM = (頻率 × 60) / 極對數
- **逾時處理**：超過 1 秒無訊號時 RPM 設為 0

### 3. BLE WiFi 配置
- **裝置名稱**：可設定（預設："GMT_Motor_BLE"）
- **單一特徵值**：使用一個特徵值進行狀態讀取與命令寫入
- **憑證格式**：傳送 "ssid:password" 單一訊息
- **BLE 命令**：
  - `"ssid:password"` - 提供 WiFi 憑證
  - `"START_WEB"` - 手動啟動 Web 伺服器
  - `"IP"` - 查詢 IP 位址（解決 BLE 通知截斷問題）
  - `"VER"` - 查詢韌體版本（回傳 `VERSION:x.x.x`）
  - `"LED:value"` - 設定 RGB LED 亮度（0-255，回傳 `LED_BRIGHTNESS:value`）
- **狀態更新**：透過 BLE 通知提供即時連線進度
- **持續運作**：WiFi 連線後 BLE 保持啟用以接收後續命令

### 4. CDC Console 命令介面
- **存取方式**：透過 USB-CDC 序列埠（115200 baud）
- **獨立運作**：完全不需 BLE 即可設定整個系統
- **可用命令**：
  - `help` - 顯示所有可用命令
  - `status` / `show` - 顯示完整系統設定（格式化表格）
  - `set <param> <value>` - 修改設定：
    - `set pwm_freq <Hz>` - PWM 頻率（10-500000）
    - `set pwm_duty <%>` - PWM 責任週期（0-100）
    - `set led_brightness <0-255>` - RGB LED 亮度
    - `set pole_pairs <1-12>` - 馬達極對數
    - `set max_freq <Hz>` - 最大頻率限制
    - `set wifi_ssid <ssid>` - 設定 WiFi SSID（儲存至 EEPROM）
    - `set wifi_password <password>` - 設定 WiFi 密碼（儲存至 EEPROM）
  - `save` - 儲存所有設定至 EEPROM
  - `load` - 從 EEPROM 還原設定
  - `reset` - 重設所有設定為出廠預設值
  - `wifi <ssid> <password>` - 設定 WiFi 憑證並立即連線
  - `wifi connect` - 使用已儲存的 WiFi 憑證連線
  - `ip` - 顯示目前 IP 位址、閘道、子網路、DNS
  - `start_web` - 手動啟動 Web 伺服器（需已連線 WiFi）
- **典型工作流程**：`set wifi_ssid` → `set wifi_password` → `save` → `wifi connect` → `ip` → `start_web`

### 5. RGB LED 狀態指示
- **硬體**：WS2812 RGB LED on GPIO 48（ESP32-S3-DevKitC-1 內建）
- **狀態顯示**：
  - **藍色慢閃（1 Hz）**：BLE 配置模式，等待憑證
  - **黃色快閃（200ms）**：WiFi 連線中
  - **綠色恆亮**：WiFi 已連線，系統運作中
  - **紅色閃爍（500ms）**：WiFi 斷線
- **亮度控制**：可透過 Web UI、BLE 或 CDC Console 調整（0-255，預設 25）
- **持久化**：亮度設定儲存至 EEPROM

### 6. Web 儀表板功能

#### 即時 RPM 顯示
- 大型顯示，1 位小數精度
- 色彩編碼視覺強調
- 平滑數值轉換與閃爍效果

#### PWM 頻率控制
- 下拉選單選擇最大頻率限制（1kHz、10kHz、50kHz、100kHz、500kHz）
- 即時滑桿控制（0-500kHz 範圍）
- 數值輸入欄位供精確輸入
- 上/下按鈕，可設定步進值（1、10、100 Hz）
- 同步滑桿與輸入欄位更新

#### PWM 責任週期控制
- 即時滑桿控制（0-100%）
- 數值輸入欄位供精確輸入
- 上/下按鈕，可設定步進值（0.1%、1%、5%、10%）
- 預設按鈕：0%、10%、25%、50%、75%、100%
- 2×3 格狀配置

#### RGB LED 控制
- 亮度滑桿（0-255）
- 即時預覽 LED 顏色與亮度
- 設定持久化至 EEPROM

#### 設定管理
- **儲存**：將頻率、責任週期、最大頻率、極對數、LED 亮度儲存至 EEPROM
- **載入**：從 EEPROM 還原已儲存設定
- **預設值**：開機時 10kHz 頻率、0% 責任週期

#### 系統狀態面板
- 目前 PWM 頻率與責任週期
- 作用中極對數與最大頻率設定
- 系統運作時間（HH:MM:SS 格式）
- WiFi 連線狀態（含脈衝動畫）
- 韌體版本顯示
- 可用記憶體顯示
- 即時通訊狀態

### 7. 視覺回饋系統
- 輸入驗證，具色彩編碼邊框
- API 呼叫期間的載入指示器
- 成功/錯誤 toast 通知
- 數值變化的平滑動畫
- 響應式設計，支援行動裝置

## API 端點

### 馬達控制 API

#### **GET /api/status**
回傳完整系統狀態，包含所有馬達參數。
- **回應**：JSON，包含 frequency、duty、polePairs、rpm、uptime、WiFi 狀態、firmwareVersion、ledBrightness、可用堆積等。

#### **POST /api/pwm**
立即更新 PWM 參數：
- **參數**：
  - `frequency` (10-500000 Hz)
  - `duty` (0-100%)
- **回應**：`{success: true/false, message: "..."}`

#### **GET /api/rpm**
回傳目前 RPM 測量值與相關參數。
- **回應**：JSON，包含 rpm、polePairs、frequency、duty

#### **POST /api/pole-pairs**
設定馬達極對數以計算 RPM：
- **參數**：`polePairs` (1-12)
- **回應**：`{success: true/false, message: "..."}`

### LED 控制 API

#### **GET /api/led-brightness**
取得目前 RGB LED 亮度。
- **回應**：`{success: true, brightness: 0-255}`

#### **POST /api/led-brightness**
設定 RGB LED 亮度：
- **參數**：`brightness` (0-255)
- **回應**：`{success: true/false, message: "..."}`

### 設定管理 API

#### **POST /api/save**
儲存目前設定至 EEPROM。
- **回應**：`{success: true, message: "Settings saved to EEPROM"}`

#### **POST /api/load**
從 EEPROM 載入設定並套用至馬達。
- **回應**：JSON，包含成功狀態與所有載入的參數

### 設定 API

#### **GET /api/config**
取得目前標題、副標題、BLE 名稱、步進值與語言。
- **回應**：JSON，包含 title、subtitle、bleDeviceName、dutyStepSize、freqStepSize、language

#### **POST /api/config**
更新顯示設定與 UI 設定：
- **Content-Type**：`application/json`
- **參數**：title、subtitle、bleDeviceName、dutyStepSize、freqStepSize、language
- **回應**：`{success: true, message: "Configuration updated", ...}`

### 回應格式
所有 API 使用一致的 JSON 回應格式：
- **成功**：`{success: true, message: "...", ...}`
- **錯誤**：`{success: false, message: "錯誤描述"}`

## 專案狀態

✅ **完整實作** - 所有規格需求已完成：

- ✅ PWM 產生，具頻率自適應解析度（10 Hz - 500 kHz）
- ✅ 使用 MCPWM capture 硬體週邊進行 RPM 測量，可設定極對數
- ✅ BLE WiFi 配置，具單一特徵值介面與多種命令
- ✅ 透過 BLE 或 CDC Console 手動啟動 Web 伺服器
- ✅ 完整的 Web 儀表板，具即時控制與 RGB LED 控制
- ✅ 設定持久化與設定管理（包含 WiFi 憑證）
- ✅ USB-CDC 支援，可完全不使用 BLE 進行設定
- ✅ CDC Console 命令介面，具完整系統設定能力
- ✅ RGB LED 狀態指示器，可調亮度
- ✅ 韌體版本管理與查詢
- ✅ 多語言支援（英文/中文）
- ✅ 完整 API 文件與錯誤處理
- ✅ 響應式設計，支援行動與桌面存取

## 安裝與設定

### 1. 硬體設定
1. 將馬達驅動器連接至 GPIO 10
2. 將轉速計訊號連接至 GPIO 11
3. 確保共地連接
4. 透過 USB 或外部電源供電給 ESP32-S3

### 2. 軟體安裝
1. 在 VS Code 中安裝 PlatformIO
2. 克隆/下載此專案
3. 在 PlatformIO 中開啟專案
4. 建置並上傳至 ESP32-S3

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
- 監控序列輸出以驗證成功初始化
- 首次上傳可能需要按住 BOOT 按鈕進入下載模式
- 上傳韌體後 USB-CDC 序列埠可能會斷線/重連
- 序列埠設定於 `platformio.ini` 中的 `upload_port`（預設 COM22）

### 3. 初始設定方式

#### 方式 A：使用 CDC Console（推薦，無需 BLE）
1. 上傳韌體並開啟序列監控器（115200 baud）
2. 系統啟動後，輸入以下命令：
```bash
# 設定 WiFi 憑證
set wifi_ssid YourSSID
set wifi_password YourPassword
save                    # 儲存至 EEPROM

# 連線 WiFi
wifi connect            # 使用已儲存的憑證連線

# 檢查 IP 位址
ip                      # 顯示 IP、閘道、子網路、DNS

# 啟動 Web 伺服器
start_web               # 啟動 Web 伺服器

# 查看完整系統狀態
status                  # 顯示所有設定
```
3. 在瀏覽器中存取顯示的 IP 位址

#### 方式 B：透過 BLE 設定
1. ESP32-S3 開機（BLE 自動啟動，WiFi 停用）
2. 連接至 BLE 裝置（預設："GMT_Motor_BLE"）
3. **寫入 WiFi 憑證**：傳送 "ssid:password" 至控制特徵值
4. **讀取憑證確認**：裝置回應 "RECEIVED:ssid:****"
5. **監控連線**：接收狀態通知：
   - "CONNECTING" - WiFi 連線進行中
   - "WIFI_CONNECTED:192.168.0.107" - WiFi 連線成功
   - "READY_FOR_WEB:192.168.0.107" - 準備啟動 Web 伺服器
6. **啟動 Web 伺服器**：傳送 "START_WEB" 至控制特徵值
7. **確認**：裝置回應 "WEB_STARTED:192.168.0.107"
8. 在瀏覽器中存取提供的 IP 位址

## BLE 配置協定

ESP32-S3 使用簡化的 BLE 介面，具單一特徵值供讀取與寫入操作：

### Service 與 Characteristic UUID
| 元件 | UUID | 用途 |
|------|------|------|
| **BLE Service** | `6e400001-b5a3-f393-e0a9-e50e24dcca9e` | 主要配置服務 |
| **控制 Characteristic** | `6e400002-b5a3-f393-e0a9-e50e24dcca9e` | 單一特徵值供讀取/寫入/通知 |

### BLE 通知設定
**重要**：要接收狀態通知，您必須在控制特徵值上啟用通知：

1. **連接至裝置**：在 BLE 應用程式中連接至 "GMT_Motor_BLE"
2. **啟用通知**：
   - 在 nRF Connect 中：點擊控制特徵值旁的通知圖示（📱）
   - 在其他應用程式中：為特徵值 `6e400002-b5a3-f393-e0a9-e50e24dcca9e` 啟用通知/指示
3. **驗證訂閱**：您應該看到「已啟用通知」或類似確認訊息
4. **傳送命令**：現在您可以傳送 WiFi 憑證並接收即時狀態更新

### 通訊協定

#### 1. WiFi 憑證設定
- **寫入**：`"ssid:password"`（例如："MyWiFi:MyPassword123"）
- **讀取回應**：`"RECEIVED:ssid:****"`（回應憑證，密碼已遮罩）
- **通知**：連線期間的即時狀態更新

#### 2. 狀態通知
- `"WAITING"` - 準備接收憑證
- `"CONNECTING"` - WiFi 連線進行中
- `"WIFI_CONNECTED:192.168.0.111"` - WiFi 已連線，含 IP 位址（BLE 中可能截斷）
- `"READY_FOR_WEB:192.168.0.111"` - 準備啟動 Web 伺服器（BLE 中可能截斷）

**注意**：BLE 通知可能截斷長 IP 位址。完整 IP 位址始終顯示於序列監控器輸出。若要取得完整 IP 位址，請檢查序列 console 或使用 IP 命令。

#### 3. Web 伺服器啟動
- **寫入**：`"START_WEB"`
- **讀取回應**：`"WEB_STARTED:192.168.0.107"`
- Web 儀表板現在可透過 IP 位址存取

#### 4. IP 位址查詢
- **寫入**：`"IP"`
- **讀取回應**：`"192.168.0.111"`（僅 IP 位址，無截斷）
- WiFi 連線建立後隨時可用
- BLE 通知截斷時很有用

#### 5. 韌體版本查詢
- **寫入**：`"VER"`
- **讀取回應**：`"VERSION:1.0.0"`
- 隨時可用

#### 6. LED 亮度控制
- **寫入**：`"LED:128"`（0-255）
- **讀取回應**：`"LED_BRIGHTNESS:128"`
- 即時更新 RGB LED 亮度

#### 7. 錯誤回應
- `"ERROR:Use format 'ssid:password', 'START_WEB', 'IP', 'VER', or 'LED:value'"` - 無效的命令格式
- `"ERROR:Not ready for web server start"` - 過早嘗試啟動 Web
- `"ERROR:WiFi not connected"` - WiFi 連線前請求 IP
- `"FAILED:Connection timeout"` - WiFi 連線失敗

## 設定參數

### 預設設定
- **頻率**：10,000 Hz (10 kHz)
- **責任週期**：0%
- **極對數**：2
- **最大頻率**：100,000 Hz (100 kHz)
- **RGB LED 亮度**：25 (0-255)
- **標題**："GMT Motor Control"
- **副標題**："PWM Control & RPM Monitor"
- **BLE 裝置名稱**："GMT_Motor_BLE"
- **責任週期步進值**：1.0%
- **頻率步進值**：10 Hz
- **語言**："zh-CN"（簡體中文）

### 可調整範圍
- **PWM 頻率**：10 Hz - 500 kHz
- **責任週期**：0 - 100%（0.1% 解析度）
- **極對數**：1 - 12
- **LED 亮度**：0 - 255
- **步進值**：頻率與責任週期皆可設定

## 故障排除

### 常見問題

1. **BLE 不可見**
   - 確保 ESP32-S3 已供電且正確程式化
   - 檢查序列監控器的 BLE 初始化訊息
   - 驗證設定中的 BLE 裝置名稱
   - 嘗試重新啟動 ESP32-S3

2. **BLE 通知無法運作**
   - **啟用通知**：必須在特徵值 `6e400002-b5a3-f393-e0a9-e50e24dcca9e` 上啟用通知
   - **在 nRF Connect 中**：點擊 RX 特徵值旁的通知/指示圖示
   - **驗證訂閱**：尋找「已啟用通知」確認訊息
   - **檢查序列監控器**：ESP32-S3 日誌顯示「Control characteristic notified with status: ...」
   - **重新連線**：如果通知停止運作，嘗試斷線並重新連線

3. **BLE IP 位址截斷**
   - **已知限制**：BLE 特徵值大小可能在通知中截斷長 IP 位址
   - **解決方案**：透過 BLE 傳送 `"IP"` 命令以取得完整 IP 位址，無截斷
   - **替代方法**：檢查序列監控器的完整 IP 位址：`✅ WiFi connected successfully! IP Address: 192.168.0.111`
   - **或使用 CDC Console**：輸入 `ip` 命令取得完整 IP 資訊

4. **WiFi 連線失敗**
   - 驗證 SSID 與密碼格式："ssid:password"
   - 檢查 ESP32-S3 附近的 WiFi 訊號強度
   - 確保 WiFi 網路支援 ESP32-S3（僅 2.4GHz）
   - 監控 BLE 通知或序列埠以取得特定錯誤訊息

5. **無法載入 Web 介面**
   - 確認您已透過 BLE 或 CDC Console 傳送 "START_WEB" 命令
   - 檢查您是否收到 "WEB_STARTED:IP" 回應
   - 驗證 SPIFFS 上傳成功完成（`pio run --target uploadfs`）
   - 確保 ESP32-S3 與客戶端裝置在同一網路
   - 嘗試在瀏覽器中直接存取 IP 位址

6. **RPM 讀數不準確**
   - 驗證轉速計訊號連接至 GPIO 11
   - 檢查極對數設定是否符合您的馬達（預設：2）
   - 確保轉速計訊號位準為 3.3V 相容
   - 監控序列輸出以取得 MCPWM capture 除錯資訊

7. **PWM 無法運作**
   - 檢查馬達驅動器連接至 GPIO 10
   - 驗證驅動器接受 3.3V 邏輯位準
   - 監控序列輸出以取得錯誤訊息
   - 測試 0%、50%、100% 責任週期是否正確

8. **CDC Console 無法運作**
   - 確認序列監控器設為 115200 baud
   - 確保序列監控器傳送換行字元
   - 上傳韌體後序列埠可能變更（USB-CDC 模式）
   - 嘗試重新連線序列埠

9. **LED 亮度無法變更**
   - 檢查是否在變更 `motorSettings.ledBrightness` 後呼叫 `setLEDBrightness()`
   - 透過 Web UI、BLE 或 CDC Console 測試
   - 監控序列輸出的 💡 LED 亮度事件

10. **已儲存的 WiFi 未自動連線**
    - 系統設計上需手動連線
    - 使用 `wifi connect`（CDC Console）或透過 BLE 傳送憑證
    - 檢查 `status` 命令以驗證已儲存的憑證

### 序列監控器除錯
系統透過序列介面（115200 baud）提供完整日誌：
- 系統初始化與元件狀態
- BLE 廣播與連線事件
- WiFi 連線進度與 IP 分配
- PWM 頻率/責任週期設定確認
- RPM 計算更新與 MCPWM capture 事件
- API 請求處理與回應
- 錯誤訊息與故障排除資訊
- CDC Console 命令執行

#### 重要的除錯訊息：
- `✅ BLE Provisioning started successfully` - BLE 已就緒
- `📱 BLE client connected` - 裝置透過 BLE 連線
- `📡 Received command: ssid:password` - 已接收憑證
- `✅ WiFi connected successfully!` - WiFi 連線已建立
- `🌐 Web server start command received` - Web 伺服器啟動
- `✅ Web server is now running!` - 儀表板可存取
- `💡 LED brightness set to: X` - LED 亮度已設定
- `✅ Settings saved` - 設定已儲存至 EEPROM
- `✅ Settings loaded` - 設定已從 EEPROM 載入

#### CDC Console 測試順序（無 BLE）：
```bash
# 1. 上傳並監控
pio run --target upload && pio run --target uploadfs && pio device monitor

# 2. 尋找初始化與設定載入
# 應該看到：「✅ Settings loaded: ... LED Brightness=25」
# 應該看到：「📡 Saved WiFi SSID: ...」（如果先前已儲存）

# 3. 透過 CDC Console 設定
set wifi_ssid YourSSID
set wifi_password YourPassword
save                    # 持久化至 EEPROM
wifi connect            # 連線至 WiFi
ip                      # 驗證 IP 位址
start_web               # 啟動 Web 伺服器

# 4. 存取儀表板
# 導覽至 'ip' 命令顯示的 IP
# 測試所有控制項，包含 LED 亮度滑桿

# 5. 測試持久化
# 按 RESET 按鈕或重新上傳韌體
# 輸入：status          # 應該顯示已儲存的 WiFi 憑證
# 輸入：wifi connect    # 應該使用已儲存的憑證連線
```

## 進階功能

### 多語言支援
- **支援語言**：英文（"en"）、簡體中文（"zh-CN"）
- **設定方式**：透過 Web 儀表板設定面板
- **持久化**：語言偏好儲存至 EEPROM
- **預設**：簡體中文（GMT Motor Control 品牌）

### 可自訂介面
- **儀表板標題**：可設定主標題（最多 50 字元）
- **儀表板副標題**：可設定副標題（最多 50 字元）
- **BLE 裝置名稱**：可自訂藍牙名稱（最多 30 字元）
- **步進值**：可設定責任週期與頻率的遞增/遞減步進
- **即時更新**：所有變更立即生效，無需重啟

### 步進值設定
- **責任週期步進值**：0.1%、1%、5%、10%（可設定預設：1%）
- **頻率步進值**：1 Hz、10 Hz、100 Hz、1000 Hz（可設定預設：10 Hz）
- **EEPROM 儲存**：步進值偏好在電源循環間保留
- **UI 整合**：步進值控制滑桿遞增與 +/- 按鈕調整

### 系統狀態機
系統透過明確的狀態運作：
1. **SYSTEM_BLE_PROVISIONING**：開機時初始狀態
   - BLE 廣播啟用，WiFi 停用
   - RGB LED：藍色慢閃（1 Hz）
2. **SYSTEM_WIFI_CONNECTING**：接收憑證後
   - 嘗試 WiFi 連線（30 秒逾時）
   - RGB LED：黃色快閃（5 Hz）
3. **SYSTEM_WIFI_CONNECTED**：WiFi 已連線，Web 伺服器未啟動
   - 等待手動 "START_WEB" 命令
   - BLE 保持啟用
4. **SYSTEM_RUNNING**：完全運作
   - Web 伺服器啟用並提供儀表板
   - BLE 與 WiFi 並存
   - RGB LED：綠色恆亮（已連線）或紅色閃爍（斷線）

## 效能規格

- **PWM 解析度**：10-bit (1024 levels)，具頻率自適應縮放
- **PWM 準確度**：設定值的 ±0.1%，對 0% 與 100% 有特殊處理
- **PWM 範圍**：10 Hz 至 500 kHz，具即時頻率調整
- **RPM 更新速率**：10 Hz (100ms 間隔)，使用 MCPWM capture 硬體週邊
- **RPM 範圍**：0-999,999 RPM（取決於馬達極對數設定）
- **RPM 解析度**：12.5ns（80 MHz 硬體計時器）
- **Web 更新速率**：1 Hz 即時輪詢，具去抖動 API 呼叫（300ms）
- **記憶體使用**：~67KB RAM (20.5%)，~245KB 可用堆積典型值
- **Flash 使用**：~1.4 MB 應用程式韌體（16MB 總容量）
- **PSRAM**：8MB OPI PSRAM 可用於擴充
- **BLE 範圍**：標準 Class 2 藍牙 LE（約 10 公尺）
- **WiFi 標準**：802.11 b/g/n（僅 2.4 GHz）
- **API 回應時間**：大多數端點 <100ms
- **設定持久化**：EEPROM 儲存，具無限次讀寫循環

## 安全考量

1. **馬達額定值**：確保馬達驅動器可處理所需的 PWM 頻率
2. **電源供應**：驗證馬達與 ESP32-S3 有足夠的電流容量
3. **訊號位準**：確認轉速計輸出 3.3V 相容訊號
4. **接地**：維持所有元件間適當的接地連接
5. **散熱**：在高責任週期時監控馬達驅動器溫度
6. **WiFi 安全性**：WiFi 憑證以明文儲存於 EEPROM - 適合開發/測試，不適合生產環境

## 已知限制

- WiFi 僅支援 2.4 GHz（ESP32-S3 硬體限制）
- BLE 通知可能截斷長字串（使用 CDC `ip` 命令或 BLE "IP" 命令取得完整位址）
- SPIFFS 空間有限（預設 ~1.5 MB，可擴充至 16MB Flash）
- 最大 PWM 頻率取決於所需解析度（取捨）
- RPM 測量需要 3.3V 相容的轉速計訊號
- WiFi 憑證以明文儲存於 EEPROM - 適合開發/測試
- 系統不會在開機時自動連線已儲存的 WiFi - 需手動 `wifi connect` 或 BLE 配置
- **ESP32-S3 特定**：
  - 首次上傳可能需要按住 BOOT 按鈕進入下載模式
  - USB-CDC 模式：韌體上傳後序列埠可能斷線/重連
  - GPIO 19-20 在啟用 USB-CDC 時保留給 USB 功能使用
  - MCPWM API 使用 80 MHz APB 時鐘進行 capture 計時
- **PSRAM (N16R8)**：
  - PSRAM 比內部 SRAM 慢（~40 MB/s vs ~200 MB/s）
  - 最適合用於大型緩衝區，不適合高頻存取
  - 啟用時功耗稍高
  - 開機時透過序列輸出驗證 PSRAM 偵測

## 授權

本專案以現狀提供，供教育與開發用途。請根據您的特定需求進行修改與使用。

## 支援

若需技術支援或功能請求，請參閱專案文件或聯絡開發團隊。