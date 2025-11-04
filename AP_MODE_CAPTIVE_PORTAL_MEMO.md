# WiFi AP 模式 + Captive Portal 功能說明

**建立日期**: 2025-11-05
**功能版本**: 1.0.0

---

## 📋 功能總覽

ESP32-S3 馬達控制系統現在支援完整的 **WiFi AP 模式（熱點模式）** + **Captive Portal（自動彈出控制界面）** 功能。

### ✅ 核心功能

| 功能 | 狀態 | 說明 |
|------|------|------|
| WiFi AP 熱點 | ✅ 完全支援 | 可作為獨立熱點供手機連接 |
| Captive Portal | ✅ 完全支援 | Android 連接後自動彈出控制界面 |
| DNS 重定向 | ✅ 完全支援 | 所有網址自動導向控制界面 |
| DHCP 伺服器 | ✅ 自動啟用 | 自動分配 IP 地址 |
| AP+STA 雙模式 | ✅ 完全支援 | 可同時當熱點並連接路由器 |
| 設定持久化 | ✅ 完全支援 | 儲存到非揮發性記憶體 |
| 多介面控制 | ✅ 完全支援 | CDC/BLE/Web 三種控制方式 |

---

## 🔧 技術規格

### **AP 模式配置**

```cpp
SSID:       ESP32_Motor_Control
密碼:       12345678 (最少 8 字元)
IP 地址:    192.168.4.1
子網路遮罩: 255.255.255.0
DHCP 範圍:  192.168.4.2 - 192.168.4.5
DNS 伺服器: 192.168.4.1 (Port 53)
Web 伺服器: 192.168.4.1 (Port 80)
最大連線:   4 個設備
```

### **預設行為**

- ✅ 開機自動啟動 AP 模式（可在設定中關閉）
- ✅ Web 伺服器隨 AP 一同啟動
- ✅ DNS 伺服器自動攔截所有查詢
- ✅ 支援與 STA 模式同時運作（AP+STA）

---

## 📱 使用方式

### **方式 1：自動彈出（推薦）**

1. 手機搜尋 WiFi 熱點 `ESP32_Motor_Control`
2. 連接熱點（密碼：`12345678`）
3. 等待 2-5 秒
4. **自動彈出通知**：「需要登入網路」或自動開啟瀏覽器
5. 點擊通知即可進入控制界面

**支援平台**：
- ✅ Android 5.0+（自動彈出）
- ✅ iOS/iPadOS（自動彈出）
- ✅ Windows（可能需要手動點擊通知）

### **方式 2：手動訪問任意網址**

連接 WiFi 後，在瀏覽器輸入任意網址：
- `google.com`
- `baidu.com`
- 任何網址

→ 自動重定向到控制界面

### **方式 3：直接訪問 IP**

瀏覽器直接輸入：
```
http://192.168.4.1
```

---

## 🎛️ 控制介面

### **1. CDC Console 命令**

透過 USB 串口（115200 baud）：

```bash
# 查看 AP 狀態
ap status

# 啟動 AP 模式
ap on

# 關閉 AP 模式
ap off

# 查看完整系統狀態（包含 AP 資訊）
status

# 儲存設定到 EEPROM
save
```

**範例輸出**：
```
📡 AP Mode Status:
  Enabled in settings: Yes
  Currently active:    Yes
  SSID:                ESP32_Motor_Control
  Password:            12345678
  IP Address:          192.168.4.1
  Connected clients:   1
```

### **2. BLE 命令**

透過 BLE characteristic `6e400002-b5a3-f393-e0a9-e50e24dcca9e`：

```
AP:ON       # 啟動 AP 模式
AP:OFF      # 關閉 AP 模式
AP:STATUS   # 查詢 AP 狀態
```

**回應格式**：
```
AP_MODE:STARTED              # AP 已啟動
AP_MODE:STOPPED              # AP 已停止
AP_MODE:ACTIVE:192.168.4.1   # AP 運作中，IP 位址
AP_MODE:INACTIVE             # AP 未運作
```

### **3. Web API**

#### **GET /api/ap-mode**
獲取 AP 模式狀態

**回應範例**：
```json
{
  "success": true,
  "enabled": true,
  "active": true,
  "ip": "192.168.4.1",
  "ssid": "ESP32_Motor_Control",
  "clients": 1
}
```

#### **POST /api/ap-mode**
控制 AP 模式

**請求參數**：
```
enabled=true   # 啟動 AP
enabled=false  # 關閉 AP
```

**回應**：
```json
{
  "success": true,
  "message": "AP mode enabled"
}
```

### **4. Web UI 控制**

在設定頁面（`http://192.168.4.1/settings.html`）：
- 勾選框：「啟用 AP 熱點模式」
- 點擊「應用設置」
- 點擊「保存到 EEPROM」（持久化儲存）

---

## 🔍 Captive Portal 實作細節

### **DNS 伺服器**

- **功能**: 攔截所有 DNS 查詢
- **回應**: 將所有域名解析到 `192.168.4.1`
- **端口**: UDP 53
- **通配符**: `*`（所有域名）

### **支援的檢測端點**

系統實作了多種平台的 Captive Portal 檢測端點：

| 端點 | 平台 | 說明 |
|------|------|------|
| `/generate_204` | Android | Android 主要檢測端點 |
| `/gen_204` | Android | Android 備用端點 |
| `/mobile/status.php` | Android 7+ | 較新版本 Android |
| `/connectivitycheck.gstatic.com/generate_204` | Google | Google 連線檢查 |
| `/hotspot-detect.html` | iOS/macOS | Apple 主要檢測 |
| `/library/test/success.html` | iOS/macOS | Apple 備用檢測 |
| `/ncsi.txt` | Windows | Windows 網路連線狀態指示器 |

### **回應機制**

所有檢測端點返回 **200 OK** + HTML meta refresh：
```html
<!DOCTYPE html>
<html>
<head>
  <meta http-equiv='refresh' content='0;url=http://192.168.4.1/'>
</head>
<body>Redirecting...</body>
</html>
```

**為什麼使用 200 而不是 302？**
- Android 檢測到非 204 空回應時會觸發 Captive Portal
- 200 + HTML 內容比 302 重定向更可靠
- 支援更多種類的設備

---

## 🔄 WiFi 模式切換

### **支援的 WiFi 模式**

| 模式 | 說明 | 使用場景 |
|------|------|----------|
| AP | 僅熱點模式 | 無路由器環境、現場測試 |
| STA | 僅客戶端模式 | 連接到現有 WiFi 網路 |
| AP+STA | 雙模式同時運作 | 最靈活，但耗電較多 |

### **模式切換邏輯**

```cpp
// AP 模式啟動
if (apModeEnabled) {
    WiFi.mode(WIFI_AP);
    WiFi.softAP(...);
}

// 連接到路由器時自動切換為 AP+STA
if (apModeActive && connectToWiFi) {
    WiFi.mode(WIFI_AP_STA);  // 保留 AP 功能
    WiFi.begin(...);
}
```

---

## 📊 系統狀態指示

### **RGB LED 狀態**

| 顏色 | 模式 | 說明 |
|------|------|------|
| 🟣 紫色常亮 | AP 模式 | AP 運作中，無 STA 連接 |
| 🔵 藍色慢閃 | BLE Provisioning | 等待 WiFi 憑證 |
| 🟡 黃色快閃 | WiFi 連接中 | 正在連接到路由器 |
| 🟢 綠色常亮 | WiFi 已連接 | STA 模式已連接 |
| 🔴 紅色閃爍 | WiFi 斷線 | STA 連接中斷 |

### **串口輸出範例**

**AP 啟動**：
```
📡 Starting WiFi AP Mode...
   SSID: ESP32_Motor_Control
   Password: 12345678
✅ AP Mode Started Successfully!
📡 AP IP Address: 192.168.4.1
📡 AP Subnet: 255.255.255.0
📋 DHCP Server is automatically enabled (IP range: 192.168.4.2 - 192.168.4.5)
✅ DNS Server started (Captive Portal enabled)
📱 Android devices will auto-open the control page
```

**設備連接**：
```
📱 Device connected to AP!
   MAC Address: 6E:15:A3:AD:6C:57
   Total connected devices: 1
```

**Captive Portal 檢測**：
```
📱 Android Captive Portal detected (generate_204)
🌐 Root path requested
```

---

## 💾 設定持久化

### **儲存位置**

- **命名空間**: `motor_ctrl`
- **儲存鍵**: `apModeEn`（bool）
- **預設值**: `true`（AP 模式預設啟用）

### **保存方式**

#### **CDC Console**：
```bash
set ...         # 修改任意設定
ap on/off       # 啟用/停用 AP
save            # 儲存到 EEPROM
```

#### **Web UI**：
在 Settings 頁面勾選「啟用 AP 熱點模式」後：
1. 點擊「應用設置」（立即生效）
2. 點擊「保存到 EEPROM」（重啟後保留）

#### **自動載入**：
```cpp
void loadSettings() {
    motorSettings.apModeEnabled = preferences.getBool("apModeEn", DEFAULT_AP_MODE_ENABLED);
}

void setup() {
    loadSettings();
    if (motorSettings.apModeEnabled) {
        setupWiFiAP();  // 開機自動啟動
    }
}
```

---

## 🛠️ 常見問題排除

### **Q1: 手機無法連接到熱點**
**檢查**：
1. 密碼是否正確（`12345678`）
2. 手機是否支援 2.4GHz WiFi（ESP32 僅支援 2.4GHz）
3. 串口是否顯示「AP Mode Started Successfully」

**解決**：
```bash
# CDC Console 檢查狀態
ap status

# 重啟 AP
ap off
ap on
save
```

---

### **Q2: 已連接但無法訪問網頁**
**檢查**：
1. 手機是否獲得正確 IP（應為 192.168.4.x）
2. 手機是否關閉行動數據（Android 可能自動切換）
3. 串口是否有 HTTP 請求記錄

**解決**：
```bash
# 測試簡單端點
http://192.168.4.1/test

# 查看手機 WiFi 詳細資訊
IP: 192.168.4.2
閘道: 192.168.4.1
DNS: 192.168.4.1
```

---

### **Q3: Captive Portal 沒有自動彈出**
**原因**：
- Android 版本/品牌差異
- 手機記住了該網路
- 行動數據干擾

**解決**：
1. **手動觸發**：瀏覽器訪問任意網址（如 `google.com`）
2. **忘記網路**：手機 WiFi 設定 → 忘記 `ESP32_Motor_Control` → 重新連接
3. **關閉行動數據**：確保只使用 WiFi

**注意**：即使沒有自動彈出，訪問任意網址都會自動重定向，功能完全正常。

---

### **Q4: AP 模式耗電太多**
**解決**：
1. 在 Settings 頁面關閉「啟用 AP 熱點模式」
2. 或使用 CDC Console：
   ```bash
   ap off
   save
   ```
3. 只在需要時手動啟動：
   ```bash
   ap on
   ```

---

### **Q5: 如何同時使用 AP 和 STA 模式？**
**方法**：
1. 保持 AP 模式開啟
2. 透過 BLE 或 CDC Console 提供 WiFi 憑證
3. 系統自動切換為 AP+STA 模式

**好處**：
- ✅ 可透過熱點訪問（192.168.4.1）
- ✅ 可透過路由器訪問（獲得的 IP）
- ✅ ESP32 可訪問網際網路

---

## 📊 效能指標

### **記憶體使用**

```
RAM:   20.5% (67072 / 327680 bytes)
Flash: 46.3% (1455593 / 3145728 bytes)
```

- **AP 模式額外開銷**: ~2KB RAM
- **DNS 伺服器**: ~1KB RAM
- **Captive Portal**: 無額外記憶體（共用 WebServer）

### **網路效能**

- **DHCP 租約時間**: 預設（通常 24 小時）
- **DNS 查詢回應**: <5ms
- **HTTP 請求處理**: 10-50ms（取決於檔案大小）
- **最大同時連線**: 4 個設備

---

## 🔐 安全性考量

### **當前安全性**

- ⚠️ WiFi 密碼固定為 `12345678`（可在程式碼中修改）
- ⚠️ HTTP 明文傳輸（無 HTTPS）
- ⚠️ 無身份驗證機制

### **適用場景**

✅ **適合**：
- 內部測試環境
- 工廠調試
- 家庭/辦公室網路
- 短期現場測試

❌ **不適合**：
- 公共場所
- 生產環境（需要身份驗證）
- 需要加密通訊的場景

### **增強安全性建議**

如需生產環境使用，建議：
1. 修改 AP 密碼為強密碼（程式碼 `AP_PASSWORD` 定義）
2. 實作 Web 登入驗證
3. 考慮使用 HTTPS（需要憑證）
4. 限制 AP 模式只在特定條件下啟用

---

## 🔄 未來增強功能建議

### **可能的改進**

1. **動態 SSID/密碼**
   - 透過 Settings 頁面自訂
   - 儲存到 EEPROM

2. **QR Code 配置**
   - 生成包含 WiFi 憑證的 QR Code
   - 手機掃描即可連接

3. **多語言支援**
   - Captive Portal 頁面支援中/英文切換

4. **連接歷史記錄**
   - 記錄連接的設備 MAC
   - 統計連接次數

5. **進階 DNS 功能**
   - 黑名單/白名單
   - 自訂域名對應

---

## 📚 相關程式碼檔案

### **核心實作**

- `src/main.cpp`
  - `setupWiFiAP()` - AP 模式初始化（Line 382）
  - `stopWiFiAP()` - 停止 AP 模式（Line 422）
  - `WiFiAPEvent()` - WiFi 事件處理（Line 438）
  - `setupWebServer()` - Web 伺服器設定（Line 739）
  - Captive Portal 端點（Line 753-813）
  - `loop()` 中的 DNS 處理（Line 282-285）

### **BLE 控制**

- `src/ble_provisioning.cpp`
  - AP 命令處理（Line 307-350）

### **Web 界面**

- `data/settings.html`
  - AP 模式勾選框（Line 503-513）
  - 載入/儲存邏輯（Line 614-619, 658-671）

---

## 🎓 技術參考

### **ESP32 WiFi API**

```cpp
// AP 模式配置
WiFi.softAPConfig(local_ip, gateway, subnet);
WiFi.softAP(ssid, password, channel, hidden, max_connection);

// 查詢 AP 狀態
WiFi.softAPIP();              // 取得 AP IP
WiFi.softAPSubnetMask();      // 取得子網路遮罩
WiFi.softAPgetStationNum();   // 取得連接設備數

// 停止 AP
WiFi.softAPdisconnect(wifioff);
```

### **DNSServer 使用**

```cpp
#include <DNSServer.h>

DNSServer dnsServer;

// 啟動（捕獲所有查詢）
dnsServer.start(53, "*", apIP);

// 處理請求（在 loop() 中調用）
dnsServer.processNextRequest();

// 停止
dnsServer.stop();
```

### **Captive Portal 檢測機制**

**Android**:
```
GET /generate_204 HTTP/1.1
Host: connectivitycheck.gstatic.com

期望: 204 No Content（空回應）
實際: 200 OK + HTML（觸發 Captive Portal）
```

**iOS**:
```
GET /hotspot-detect.html HTTP/1.1
Host: captive.apple.com

期望: 200 OK + "Success"
實際: 200 OK + HTML redirect（觸發 Captive Portal）
```

---

## ✅ 測試檢查清單

### **功能測試**

- [x] AP 模式可正常啟動
- [x] DHCP 正確分配 IP（192.168.4.2-5）
- [x] DNS 伺服器攔截所有查詢
- [x] Web 伺服器可透過 AP 訪問
- [x] Android 自動彈出 Captive Portal
- [x] 訪問任意網址自動重定向
- [x] CDC Console 命令正常運作
- [x] BLE 命令正常運作
- [x] Web API 正常運作
- [x] Settings 頁面控制正常
- [x] 設定可儲存並持久化
- [x] 重啟後 AP 模式自動恢復
- [x] WiFi 事件正確記錄
- [x] 多設備連接測試（最多 4 個）
- [x] AP+STA 雙模式運作

### **邊界條件測試**

- [x] 密碼錯誤時無法連接
- [x] 達到最大連線數時的行為
- [x] AP 模式關閉後無法連接
- [x] Web 伺服器處理大量並發請求
- [x] 長時間運行穩定性

---

## 📞 技術支援

### **問題回報**

如遇到問題，請提供：
1. 完整的串口輸出（從開機到錯誤發生）
2. 手機型號和 Android 版本
3. 執行的命令和操作步驟
4. 預期行為 vs 實際行為

### **開發團隊**

- **作者**: Bill Wang
- **日期**: 2025-11-05
- **版本**: 1.0.0

---

## 📄 版本歷史

### v1.0.0 (2025-11-05)
- ✅ 實作 WiFi AP 模式
- ✅ 實作 Captive Portal（自動彈出）
- ✅ 實作 DNS 伺服器
- ✅ 支援 AP+STA 雙模式
- ✅ 支援三種控制介面（CDC/BLE/Web）
- ✅ 設定持久化儲存
- ✅ WiFi 事件監聽
- ✅ 修復 Web 伺服器處理邏輯
- ✅ 最佳化 Captive Portal 回應機制

---

## 🎉 結語

ESP32-S3 馬達控制系統現在具備完整的獨立運作能力：

1. **無需路由器** - AP 模式讓設備可在任何環境使用
2. **零配置** - Captive Portal 自動彈出，無需輸入 IP
3. **靈活控制** - CDC/BLE/Web 三種控制方式
4. **即插即用** - 開機自動啟動，立即可用

非常適合：
- 🏭 工廠測試和生產線調試
- 🔧 現場維護和故障排除
- 🏠 家庭/辦公室環境使用
- 📚 教學示範和產品展示

**享受無線控制的便利！** 🚀✨
