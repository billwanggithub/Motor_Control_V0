# App Inventor Block Diagrams Guide
# App Inventor 程序塊圖解指南

## Block Assembly Instructions 程序塊組裝說明

### 1. Screen Initialize Block 畫面初始化程序塊

```
[when Screen1.Initialize]
    |
    [do]
    |
    [set Label_Messages.Text to] — [" App started. Ready to scan for ESP32..."]
    |
    [call BluetoothLE1.StartScanning]
```

**How to build 如何組裝:**
1. From "Screen1" drawer → drag "when Screen1.Initialize"
2. From "Label_Messages" drawer → drag "set Label_Messages.Text to"
3. From "Text" drawer → drag text block, type message
4. From "BluetoothLE1" drawer → drag "call BluetoothLE1.StartScanning"
5. Connect all blocks vertically

---

### 2. Device Found Block 設備發現程序塊

```
[when BluetoothLE1.DeviceFound]
    |
    [do]
    |
    [if] — [name = "GMT_Motor_BLE"]
    |     |
    |     [then]
    |       |
    |       [set Label_Messages.Text to] — [join] — ["Found ESP32: "] — [address]
    |       |
    |       [call BluetoothLE1.StopScanning]
    |       |
    |       [set global ESP32_Address to] — [address]
    |       |
    |       [set Button_Connect.Enabled to] — [true]
```

**Step by step 逐步說明:**
1. **BluetoothLE1** drawer → "when BluetoothLE1.DeviceFound"
2. **Logic** drawer → "if/then" block
3. **Logic** drawer → "=" (equals) block
4. **BluetoothLE1** drawer → "name" getter block
5. **Text** drawer → text block with "GMT_Motor_BLE"
6. Connect equals block to if condition
7. Add actions in "then" section

---

### 3. Global Variables 全域變數

```
[initialize global ESP32_Address to] — [""]

[initialize global WiFi_SSID to] — [""]

[initialize global WiFi_Password to] — [""]
```

**How to create 如何創建:**
1. **Variables** drawer → "initialize global name to"
2. Click "name" and type variable name
3. From **Text** drawer → empty text block ""
4. Connect to variable initializer

---

### 4. Connect Button Block 連接按鈕程序塊

```
[when Button_Connect.Click]
    |
    [do]
    |
    [if] — [global ESP32_Address ≠ ""]
    |     |
    |     [then]
    |       |
    |       [call BluetoothLE1.Connect] — [address: global ESP32_Address]
    |       |
    |       [set Label_Messages.Text to] — ["Connecting to ESP32..."]
    |       |
    |       [set Button_Connect.Enabled to] — [false]
```

**Assembly steps 組裝步驟:**
1. **Button_Connect** drawer → "when Button_Connect.Click"
2. **Logic** drawer → "if/then" block
3. **Logic** drawer → "≠" (not equals) block
4. **Variables** drawer → "get global ESP32_Address"
5. **Text** drawer → empty text ""
6. Add BluetoothLE1.Connect call with address parameter

---

### 5. WiFi Dialog Blocks WiFi 對話框程序塊

```
[when Button_WiFi.Click]
    |
    [do]
    |
    [call Notifier1.ShowTextDialog]
    |    |
    |    [message: "Enter WiFi SSID:"]
    |    [title: "WiFi Setup"]
    |    [cancelable: true]

[when Notifier1.AfterTextInput]
    |
    [do]
    |
    [if] — [response ≠ ""]
    |     |
    |     [then]
    |       |
    |       [set global WiFi_SSID to] — [response]
    |       |
    |       [call Notifier1.ShowPasswordDialog]
    |       |    |
    |       |    [message: "Enter WiFi Password:"]
    |       |    [title: "WiFi Password"]
    |       |    [cancelable: true]

[when Notifier1.AfterPasswordInput]
    |
    [do]
    |
    [if] — [response ≠ ""]
    |     |
    |     [then]
    |       |
    |       [set global WiFi_Password to] — [response]
    |       |
    |       [call SendWiFiCredentials]
```

---

### 6. Send WiFi Procedure 發送WiFi程序

```
[to SendWiFiCredentials]
    |
    [do]
    |
    [set local json_data to] — [join] — ["{\"ssid\":\""] — [global WiFi_SSID] — ["\",\"password\":\""] — [global WiFi_Password] — ["\"}"]
    |
    [call BluetoothLE1.WriteStrings]
    |    |
    |    [serviceUuid: "12345678-1234-1234-1234-123456789abc"]
    |    [characteristicUuid: "87654321-4321-4321-4321-cba987654321"]
    |    [values: make a list] — [json_data]
    |
    [set Label_Messages.Text to] — [join] — ["Sent WiFi: "] — [global WiFi_SSID]
```

**Creating the JSON join block JSON組合程序塊創建:**
1. **Text** drawer → "join" block
2. Expand to 5 sockets (click blue gear icon)
3. Add text blocks: `"{\"ssid\":\""`, `"\",\"password\":\""`, `"\"}"`
4. Add variable blocks: `global WiFi_SSID`, `global WiFi_Password`

---

### 7. Browser Opening Block 瀏覽器開啟程序塊

```
[when Button_Browser.Click]
    |
    [do]
    |
    [set ActivityStarter1.Action to] — ["android.intent.action.VIEW"]
    |
    [set ActivityStarter1.DataUri to] — ["http://192.168.4.1"]
    |
    [call ActivityStarter1.StartActivity]
    |
    [set Label_Messages.Text to] — ["Opening ESP32 web server..."]
```

---

## Common Block Patterns 常見程序塊模式

### Pattern 1: Setting Text Labels 設置文字標籤
```
[set Label_Messages.Text to] — [TEXT_CONTENT]
```

### Pattern 2: Enabling/Disabling Buttons 啟用/禁用按鈕
```
[set Button_Name.Enabled to] — [true/false]
```

### Pattern 3: Conditional Logic 條件邏輯
```
[if] — [CONDITION]
  |
  [then]
    |
    [ACTION_BLOCKS]
```

### Pattern 4: BLE Write Operation BLE寫入操作
```
[call BluetoothLE1.WriteStrings]
  |
  [serviceUuid: "UUID_STRING"]
  [characteristicUuid: "UUID_STRING"] 
  [values: make a list] — [DATA]
```

---

## Block Connection Tips 程序塊連接技巧

### ✅ Correct Connections 正確連接:
- **Control blocks** (when/do/if/then) connect **vertically**
- **Data blocks** (text/numbers/variables) connect **horizontally** to **sockets**
- **Procedure calls** connect **vertically** in action sequences

### ❌ Common Mistakes 常見錯誤:
- Don't connect data blocks vertically to control blocks
- Don't leave empty sockets in procedure calls
- Don't mix up getter/setter blocks

### 🔧 Debugging Tips 調試技巧:
- **Yellow warning triangles** indicate missing connections
- **Red error blocks** show syntax problems
- **Test frequently** with AI2 Companion during development

---

## Block Organization 程序塊組織

### Group 1: Initialization 初始化組
- Screen1.Initialize
- Global variables
- BluetoothLE1.DeviceFound

### Group 2: Connection Management 連接管理組  
- Button_Connect.Click
- BluetoothLE1.Connected
- BluetoothLE1.Disconnected

### Group 3: WiFi Communication WiFi通信組
- Button_WiFi.Click
- Notifier dialogs
- SendWiFiCredentials procedure

### Group 4: Browser & Extras 瀏覽器和附加功能組
- Button_Browser.Click
- Error handling
- Additional features

---

## Testing Your Blocks 測試您的程序塊

### Step-by-step Testing 逐步測試:

1. **Build initialization blocks first** 首先構建初始化程序塊
   - Test: App starts, shows "Ready to scan" message

2. **Add device discovery** 添加設備發現
   - Test: Scans for BLE devices, finds ESP32

3. **Add connection logic** 添加連接邏輯  
   - Test: Connects to ESP32, updates status

4. **Add WiFi functionality** 添加WiFi功能
   - Test: Shows dialogs, sends credentials

5. **Add browser opening** 添加瀏覽器開啟
   - Test: Opens browser to ESP32 web interface

### Quick Test Checklist 快速測試清單:
- ✅ No yellow warning triangles
- ✅ No red error indicators  
- ✅ All sockets filled with appropriate blocks
- ✅ Variable names match exactly
- ✅ UUID strings are correct
- ✅ AI2 Companion connects successfully

This visual guide should help you understand exactly how to assemble the blocks in MIT App Inventor! The key is to work systematically, testing each section as you build it.

這個視覺化指南應該能幫助您準確理解如何在 MIT App Inventor 中組裝程序塊！關鍵是要系統性地工作，在構建每個部分時進行測試。