# ESP32 Motor Control with MIT App Inventor Tutorial
# ESP32 馬達控制 - MIT App Inventor 教程

## Overview 概述
This tutorial shows you how to create an Android app using MIT App Inventor that:
- Auto-connects to ESP32 BLE device named "GMT_Motor_BLE"
- Sends WiFi credentials to ESP32
- Opens browser to ESP32 web server
- Provides motor control interface

本教程將教您使用 MIT App Inventor 創建 Android 應用程式：
- 自動連接到名為 "GMT_Motor_BLE" 的 ESP32 BLE 設備
- 發送 WiFi 憑證到 ESP32
- 打開瀏覽器連接到 ESP32 網頁伺服器
- 提供馬達控制介面

---

## Step 1: Setup App Inventor Environment
## 步驟 1：設置 App Inventor 環境

### 1.1 Access MIT App Inventor
1. **Open browser and go to:** https://appinventor.mit.edu/
2. **Click "Create Apps!"**
3. **Sign in with Google account**
4. **Click "Start new project"**
5. **Project name:** `ESP32MotorControl`

### 1.2 Install MIT AI2 Companion (手機端)
1. **On your Android phone, install:**
   - **Google Play Store:** Search "MIT AI2 Companion"
   - **Direct APK:** Download from official MIT website
2. **Enable "Install from unknown sources" if needed**
3. **Open AI2 Companion app**

---

## Step 2: Design the User Interface (Designer View)
## 步驟 2：設計用戶界面（設計視圖）

### 2.1 Basic Layout Components

**Add these components from the Palette:**

**Screen1 Properties:**
- **Title:** "ESP32 Motor Control"
- **AlignHorizontal:** Center
- **BackgroundColor:** LightGray

**Component List (from Palette → Layout):**

1. **VerticalArrangement1**
   - **Width:** Fill parent
   - **Height:** Automatic
   - **AlignHorizontal:** Center

2. **HorizontalArrangement1** (inside VerticalArrangement1)
   - **Width:** Fill parent
   - **Height:** Automatic

3. **HorizontalArrangement2** (inside VerticalArrangement1)
   - **Width:** Fill parent
   - **Height:** Automatic

4. **HorizontalArrangement3** (inside VerticalArrangement1)
   - **Width:** Fill parent
   - **Height:** Automatic

### 2.2 Add UI Components

**From Palette → User Interface, add:**

**In HorizontalArrangement1:**
- **Label1:** 
  - **Text:** "BLE Status:"
  - **FontSize:** 18
- **Label_BLE_Status:**
  - **Text:** "Disconnected"
  - **FontSize:** 18
  - **TextColor:** Red

**In HorizontalArrangement2:**
- **Button_Connect:**
  - **Text:** "Connect to ESP32"
  - **Width:** 200 pixels
  - **Height:** 50 pixels
  - **BackgroundColor:** Blue
  - **TextColor:** White

- **Button_WiFi:**
  - **Text:** "Send WiFi"
  - **Width:** 150 pixels
  - **Height:** 50 pixels
  - **BackgroundColor:** Green
  - **TextColor:** White
  - **Enabled:** False

**In HorizontalArrangement3:**
- **Button_Browser:**
  - **Text:** "Open Web Server"
  - **Width:** 200 pixels
  - **Height:** 50 pixels
  - **BackgroundColor:** Orange
  - **TextColor:** White
  - **Enabled:** False

**In VerticalArrangement1 (bottom):**
- **Label2:**
  - **Text:** "Messages:"
  - **FontSize:** 16
- **Label_Messages:**
  - **Text:** "Ready to connect..."
  - **FontSize:** 14
  - **Width:** Fill parent
  - **Height:** 100 pixels

### 2.3 Add Bluetooth Components

**From Palette → Connectivity:**
- **BluetoothLE1** (drag to Screen1, will appear at bottom)

**From Palette → User Interface:**
- **Notifier1** (for alerts and dialogs)

**From Palette → Media:**
- **ActivityStarter1** (for opening browser)

---

## Step 3: Programming Logic (Blocks View)
## 步驟 3：程式邏輯（程序塊視圖）

### 3.1 Click "Blocks" button (top right)

### 3.2 Initialize App

**From Built-in → Screen1:**
```blocks
when Screen1.Initialize
do
  set Label_Messages.Text to "App started. Ready to scan for ESP32..."
  call BluetoothLE1.StartScanning
```

**Implementation:**
1. **Drag "when Screen1.Initialize" block**
2. **From Label_Messages → set Label_Messages.Text to**
3. **From Text → create text block with "App started..."**
4. **From BluetoothLE1 → call BluetoothLE1.StartScanning**

### 3.3 BLE Device Discovery

**Device Found Handler:**
```blocks
when BluetoothLE1.DeviceFound
do
  if get name = "GMT_Motor_BLE"
  then
    set Label_Messages.Text to join("Found ESP32: ", get address)
    call BluetoothLE1.StopScanning
    set global ESP32_Address to get address
    set Button_Connect.Enabled to true
```

**Implementation:**
1. **From BluetoothLE1 → when BluetoothLE1.DeviceFound**
2. **From Logic → if/then block**
3. **From Logic → = (equals) block**
4. **From BluetoothLE1 → get name**
5. **From Text → "GMT_Motor_BLE"**
6. **Add actions inside 'then' section**

**Add Global Variable:**
```blocks
initialize global ESP32_Address to ""
```

### 3.4 Connect Button Logic

```blocks
when Button_Connect.Click
do
  if get global ESP32_Address ≠ ""
  then
    call BluetoothLE1.Connect
      address: get global ESP32_Address
    set Label_Messages.Text to "Connecting to ESP32..."
    set Button_Connect.Enabled to false
```

### 3.5 Connection Status Handlers

**Connected Handler:**
```blocks
when BluetoothLE1.Connected
do
  set Label_BLE_Status.Text to "Connected"
  set Label_BLE_Status.TextColor to Green
  set Label_Messages.Text to "Connected to ESP32! You can now send WiFi credentials."
  set Button_WiFi.Enabled to true
  set Button_Browser.Enabled to true
```

**Disconnected Handler:**
```blocks
when BluetoothLE1.Disconnected
do
  set Label_BLE_Status.Text to "Disconnected"
  set Label_BLE_Status.TextColor to Red
  set Label_Messages.Text to "Disconnected from ESP32"
  set Button_WiFi.Enabled to false
  set Button_Browser.Enabled to false
  set Button_Connect.Enabled to true
```

### 3.6 WiFi Credentials Dialog

**Add these global variables:**
```blocks
initialize global WiFi_SSID to ""
initialize global WiFi_Password to ""
```

**WiFi Button Handler:**
```blocks
when Button_WiFi.Click
do
  call Notifier1.ShowTextDialog
    message: "Enter WiFi SSID:"
    title: "WiFi Setup"
    cancelable: true
```

**Text Dialog Response:**
```blocks
when Notifier1.AfterTextInput
do
  if get response ≠ ""
  then
    set global WiFi_SSID to get response
    call Notifier1.ShowPasswordDialog
      message: "Enter WiFi Password:"
      title: "WiFi Password"
      cancelable: true
```

**Password Dialog Response:**
```blocks
when Notifier1.AfterPasswordInput
do
  if get response ≠ ""
  then
    set global WiFi_Password to get response
    call SendWiFiCredentials
```

### 3.7 Send WiFi Credentials Procedure

**Create Custom Procedure:**
```blocks
to SendWiFiCredentials
do
  set local json_data to join(
    "{\"ssid\":\"",
    get global WiFi_SSID,
    "\",\"password\":\"",
    get global WiFi_Password,
    "\"}"
  )
  
  call BluetoothLE1.WriteStrings
    serviceUuid: "12345678-1234-1234-1234-123456789abc"
    characteristicUuid: "87654321-4321-4321-4321-cba987654321"
    values: create list with item json_data
  
  set Label_Messages.Text to join("Sent WiFi: ", get global WiFi_SSID)
```

**Implementation:**
1. **From Procedures → to procedure**
2. **Name it "SendWiFiCredentials"**
3. **Add blocks as shown above**

### 3.8 Open Browser Handler

```blocks
when Button_Browser.Click
do
  set ActivityStarter1.Action to "android.intent.action.VIEW"
  set ActivityStarter1.DataUri to "http://192.168.4.1"
  call ActivityStarter1.StartActivity
  set Label_Messages.Text to "Opening ESP32 web server..."
```

### 3.9 Error Handling

**BLE Error Handler:**
```blocks
when BluetoothLE1.BluetoothError
do
  call Notifier1.ShowAlert
    message: join("Bluetooth Error: ", get errorMessage)
  set Label_Messages.Text to get errorMessage
```

---

## Step 4: Testing Your App
## 步驟 4：測試您的應用程式

### 4.1 Live Testing with AI2 Companion

1. **In App Inventor, click "Connect" → "AI Companion"**
2. **A QR code will appear**
3. **On your phone, open MIT AI2 Companion app**
4. **Scan the QR code or enter the code manually**
5. **Your app will load on your phone instantly**

### 4.2 Test Procedure

**Test 1: Basic UI**
- ✅ App loads without crashing
- ✅ All buttons and labels are visible
- ✅ "Connect" button is enabled, others disabled

**Test 2: BLE Scanning (需要 ESP32 開機)**
- ✅ App starts scanning automatically
- ✅ Finds "GMT_Motor_BLE" device
- ✅ "Connect" button becomes enabled

**Test 3: Connection**
- ✅ Tap "Connect" button
- ✅ Status changes to "Connected"
- ✅ WiFi and Browser buttons become enabled

**Test 4: WiFi Credentials**
- ✅ Tap "Send WiFi" button
- ✅ SSID dialog appears
- ✅ Password dialog appears
- ✅ Credentials sent to ESP32

**Test 5: Browser Opening**
- ✅ Tap "Open Web Server" button
- ✅ Browser opens to ESP32 IP (192.168.4.1)

---

## Step 5: Build and Install APK
## 步驟 5：建置和安裝 APK

### 5.1 Build APK

1. **In App Inventor, click "Build" → "Android App (.apk)"**
2. **Wait for build to complete (may take 2-5 minutes)**
3. **Download will start automatically**
4. **APK file will be named: `ESP32MotorControl.apk`**

### 5.2 Install APK on Device

**Method 1: Direct Download**
1. **Download APK to phone's Downloads folder**
2. **Open file manager**
3. **Navigate to Downloads**
4. **Tap the APK file**
5. **Allow "Install from unknown sources" if prompted**
6. **Tap "Install"**

**Method 2: ADB Install**
```powershell
# If you have ADB installed:
adb install ESP32MotorControl.apk
```

**Method 3: Share via Email/Cloud**
1. **Email the APK to yourself**
2. **Open email on phone**
3. **Download and install APK**

---

## Step 6: Advanced Features (Optional)
## 步驟 6：進階功能（可選）

### 6.1 Add Motor Control Buttons

**Add to your UI:**
- **Button_Motor_Forward:** "Motor Forward"
- **Button_Motor_Reverse:** "Motor Reverse"
- **Button_Motor_Stop:** "Motor Stop"
- **Slider_Speed:** Speed control (0-100%)

**Block Logic:**
```blocks
when Button_Motor_Forward.Click
do
  call BluetoothLE1.WriteStrings
    serviceUuid: "12345678-1234-1234-1234-123456789abc"
    characteristicUuid: "11111111-1111-1111-1111-111111111111"
    values: create list with item "FORWARD"
```

### 6.2 Add Status Monitoring

**Add Timer Component:**
- **Clock1** (from Palette → Sensors)
- **TimerInterval:** 3000 (3 seconds)

**Timer Logic:**
```blocks
when Clock1.Timer
do
  if get Label_BLE_Status.Text = "Connected"
  then
    call BluetoothLE1.ReadStrings
      serviceUuid: "12345678-1234-1234-1234-123456789abc"
      characteristicUuid: "22222222-2222-2222-2222-222222222222"
```

---

## Step 7: Troubleshooting Common Issues
## 步驟 7：常見問題排除

### Issue 1: App Won't Connect to Companion
**Solution:**
- Check WiFi connection (both computer and phone on same network)
- Restart AI2 Companion app
- Try entering 6-digit code manually instead of QR scan

### Issue 2: BLE Not Working
**Solution:**
- Enable Bluetooth on phone
- Grant location permissions when prompted
- Ensure ESP32 is advertising with name "GMT_Motor_BLE"

### Issue 3: Can't Install APK
**Solution:**
- Enable "Install from unknown sources" in Android settings
- Check if phone has enough storage space
- Try downloading APK again if corrupted

### Issue 4: App Crashes on Startup
**Solution:**
- Check all component names match exactly
- Ensure no typos in UUID strings
- Test with AI2 Companion first before building APK

---

## Step 8: ESP32 Code Compatibility
## 步驟 8：ESP32 代碼兼容性

**Ensure your ESP32 code has these characteristics:**

### BLE Service Setup:
```cpp
#define SERVICE_UUID        "12345678-1234-1234-1234-123456789abc"
#define CHAR_UUID_WIFI      "87654321-4321-4321-4321-cba987654321"
#define CHAR_UUID_MOTOR     "11111111-1111-1111-1111-111111111111"
#define CHAR_UUID_STATUS    "22222222-2222-2222-2222-222222222222"

// Device name MUST be "GMT_Motor_BLE"
BLEDevice::init("GMT_Motor_BLE");
```

### WiFi Credential Handler:
```cpp
// Parse JSON: {"ssid":"MyWiFi","password":"MyPassword"}
void handleWiFiCredentials(String jsonData) {
    // Parse and connect to WiFi
    // Start web server on 192.168.4.1
}
```

---

## Step 9: Complete Block Export/Import
## 步驟 9：完整程序塊導出/導入

### 9.1 Export Your Project
1. **Projects → Export selected project (.aia) to my computer**
2. **Save as: ESP32MotorControl.aia**

### 9.2 Import Project (for sharing)
1. **Projects → Import project (.aia) from my computer**
2. **Select ESP32MotorControl.aia**
3. **Project will be restored with all blocks**

---

## Advantages of App Inventor vs Android Studio
## App Inventor 相對於 Android Studio 的優勢

### ✅ Pros:
- **Visual programming - no coding syntax errors**
- **Instant testing with AI2 Companion**
- **Automatic permissions handling**
- **No complex build configurations**
- **Easy BLE integration**
- **Drag-and-drop interface design**

### ❌ Cons:
- **Less control over app appearance**
- **Limited advanced features**
- **Larger APK file size**
- **MIT dependency for building**

---

## Summary 總結

This App Inventor tutorial provides:
1. **Complete visual programming solution** for ESP32 BLE control
2. **Step-by-step UI design** with exact component properties
3. **Full block logic** for BLE communication and WiFi sharing
4. **Live testing capability** with AI2 Companion
5. **APK building and installation** instructions
6. **Troubleshooting guide** for common issues

The App Inventor approach is **much simpler** than Android Studio, especially for beginners, while still providing full functionality for your ESP32 motor control project.

Your app will:
- ✅ Auto-connect to "GMT_Motor_BLE"
- ✅ Send WiFi credentials via BLE
- ✅ Open browser to ESP32 web server
- ✅ Provide motor control interface
- ✅ Work on any Android device

**Next Steps:**
1. Create the project in App Inventor
2. Design the UI as shown
3. Add the block logic
4. Test with AI2 Companion
5. Build and install APK
6. Test with your ESP32 hardware