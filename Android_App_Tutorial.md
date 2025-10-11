# ESP32 Motor Control Android App - Complete Tutorial

This tutorial will guide you through creating an Android app that automatically connects to your ESP32 BLE device, sends WiFi credentials, and opens the web interface.

## Overview

The Android app will:
1. Automatically scan and connect to your ESP32 BLE device
2. Get the current WiFi SSID and password from the Android phone
3. Send these credentials to the ESP32 via BLE
4. Wait for ESP32 to connect to WiFi
5. Automatically open the browser to access the ESP32 web server

## Prerequisites

- Android Studio (latest version)
- Android device with BLE support (Android 6.0+ recommended)
- Your ESP32 device running the motor control firmware
- Basic understanding of Android development

## Part 1: Setting Up the Android Project

### Step 1: Create New Android Project

1. Open Android Studio
2. Click "Create New Project"
3. Choose "Empty Activity" (not Jetpack Compose for this tutorial)
4. Configure your project:
   - **Name**: ESP32 Motor Control
   - **Package name**: com.billw.esp32motorcontrol
   - **Save location**: C:\Users\billw\AndroidStudioProjects\ESP32MotorControl
   - **Language**: Kotlin DSL (build.gradle.kts) [Recommended]
   - **Minimum SDK**: API 23 ("Marshmallow"; Android 6.0) - This covers 99.3% of devices
5. Click "Finish"

### Step 2: Add Required Permissions

Edit `app/src/main/AndroidManifest.xml`:

```xml
<?xml version="1.0" encoding="utf-8"?>
<manifest xmlns:android="http://schemas.android.com/apk/res/android"
    xmlns:tools="http://schemas.android.com/tools">

    <!-- BLE Permissions -->
    <uses-permission android:name="android.permission.BLUETOOTH" />
    <uses-permission android:name="android.permission.BLUETOOTH_ADMIN" />
    <uses-permission android:name="android.permission.ACCESS_COARSE_LOCATION" />
    <uses-permission android:name="android.permission.ACCESS_FINE_LOCATION" />
    
    <!-- For Android 12+ -->
    <uses-permission android:name="android.permission.BLUETOOTH_SCAN" />
    <uses-permission android:name="android.permission.BLUETOOTH_CONNECT" />
    
    <!-- WiFi Permissions -->
    <uses-permission android:name="android.permission.ACCESS_WIFI_STATE" />
    <uses-permission android:name="android.permission.ACCESS_NETWORK_STATE" />
    
    <!-- Internet for browser -->
    <uses-permission android:name="android.permission.INTERNET" />

    <!-- BLE Feature Required -->
    <uses-feature
        android:name="android.hardware.bluetooth_le"
        android:required="true" />

    <application
        android:allowBackup="true"
        android:dataExtractionRules="@xml/data_extraction_rules"
        android:fullBackupContent="@xml/backup_rules"
        android:icon="@mipmap/ic_launcher"
        android:label="@string/app_name"
        android:roundIcon="@mipmap/ic_launcher_round"
        android:supportsRtl="true"
        android:theme="@style/Theme.ESP32MotorControl"
        tools:targetApi="31">
        
        <activity 
            android:name=".MainActivity"
            android:exported="true">
            <intent-filter>
                <action android:name="android.intent.action.MAIN" />
                <category android:name="android.intent.category.LAUNCHER" />
            </intent-filter>
        </activity>
    </application>
</manifest>
```

**IMPORTANT:** Remove the `package="com.billw.esp32motorcontrol"` line if it exists, as this is now handled by the `namespace` in build.gradle.kts.

### Step 3: Add Dependencies

Since you're using Kotlin DSL (build.gradle.kts), edit `app/build.gradle.kts`:

**IMPORTANT: The build.gradle.kts file needs plugins at the top!**

```kotlin
plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.android")
}

android {
    namespace = "com.billw.esp32motorcontrol"
    compileSdk = 34

    defaultConfig {
        applicationId = "com.billw.esp32motorcontrol"
        minSdk = 23
        targetSdk = 34
        versionCode = 1
        versionName = "1.0"

        testInstrumentationRunner = "androidx.test.runner.AndroidJUnitRunner"
    }

    buildTypes {
        release {
            isMinifyEnabled = false
            proguardFiles(
                getDefaultProguardFile("proguard-android-optimize.txt"),
                "proguard-rules.pro"
            )
        }
    }
    
    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_1_8
        targetCompatibility = JavaVersion.VERSION_1_8
    }
    
    kotlinOptions {
        jvmTarget = "1.8"
    }
}

dependencies {
    implementation("androidx.core:core-ktx:1.12.0")
    implementation("androidx.appcompat:appcompat:1.6.1")
    implementation("com.google.android.material:material:1.10.0")
    implementation("androidx.constraintlayout:constraintlayout:2.1.4")
    
    // For JSON parsing
    implementation("com.google.code.gson:gson:2.10.1")
    
    // Testing dependencies
    testImplementation("junit:junit:4.13.2")
    androidTestImplementation("androidx.test.ext:junit:1.1.5")
    androidTestImplementation("androidx.test.espresso:espresso-core:3.5.1")
}
```

**If you prefer to use regular Gradle (build.gradle) instead:**

Replace the `app/build.gradle.kts` file with a regular `app/build.gradle` file:

```gradle
plugins {
    id 'com.android.application'
}

android {
    namespace 'com.billw.esp32motorcontrol'
    compileSdk 34

    defaultConfig {
        applicationId "com.billw.esp32motorcontrol"
        minSdk 23
        targetSdk 34
        versionCode 1
        versionName "1.0"

        testInstrumentationRunner "androidx.test.runner.AndroidJUnitRunner"
    }

    buildTypes {
        release {
            minifyEnabled false
            proguardFiles getDefaultProguardFile('proguard-android-optimize.txt'), 'proguard-rules.pro'
        }
    }
    
    compileOptions {
        sourceCompatibility JavaVersion.VERSION_1_8
        targetCompatibility JavaVersion.VERSION_1_8
    }
}

dependencies {
    implementation 'androidx.appcompat:appcompat:1.6.1'
    implementation 'com.google.android.material:material:1.10.0'
    implementation 'androidx.constraintlayout:constraintlayout:2.1.4'
    
    // For JSON parsing
    implementation 'com.google.code.gson:gson:2.10.1'
    
    // Testing dependencies
    testImplementation 'junit:junit:4.13.2'
    androidTestImplementation 'androidx.test.ext:junit:1.1.5'
    androidTestImplementation 'androidx.test.espresso:espresso-core:3.5.1'
}
```

**Quick Fix for Your Current Issue:**
1. Open your `app/build.gradle.kts` file
2. Add these lines at the very top (before the `android {` block):
```kotlin
plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.android")
}
```
3. Save the file
4. Click "Sync Now" when Android Studio prompts you
5. Try building again

## Part 2: Creating the User Interface

### Step 4: Design the Main Activity Layout

### Step 4: Design the Main Activity Layout

**Creating the Layout Folder and Files:**

Since the `layout` folder doesn't exist yet, you need to create it first:

**Method 1: Create via Android Studio UI**
1. In Android Studio, switch to **"Project"** view (not "Android" view)
2. Navigate to: `app/src/main/res/`
3. Right-click on the `res` folder
4. Select `New > Android Resource Directory`
5. **Resource Type**: Select `layout`
6. Click `OK`
7. Now right-click on the newly created `layout` folder
8. Select `New > Layout Resource File`
9. **File name**: `activity_main`
10. **Root element**: `ConstraintLayout`
11. Click `OK`

**Method 2: Create via File Menu**
1. Go to `File > New > Activity > Empty Activity`
2. **Activity Name**: `MainActivity` (if it doesn't exist)
3. **Layout Name**: `activity_main`
4. Uncheck "Generate a Layout File" if MainActivity already exists
5. This will create both the layout folder and the activity_main.xml file

**Method 3: Manual Folder Creation**
1. In your file explorer, navigate to: `C:\Users\billw\AndroidStudioProjects\ESP32MotorControl\app\src\main\res\`
2. Create a new folder called `layout`
3. Inside the `layout` folder, create a new file called `activity_main.xml`
4. Refresh your Android Studio project (File > Sync Project with Gradle Files)

**Edit the layout file (activity_main.xml):**

**Switching to Code View in Android Studio:**
1. You can see the `activity_main.xml` tab is already open in your screenshot
2. At the bottom of the editor window, you'll see three tabs:
   - **Code** (left) - for editing XML directly
   - **Split** (middle) - shows both design and code
   - **Design** (right) - visual editor (currently active)
3. Click on the **"Code"** tab to switch to XML editing mode
4. Replace the entire content with the XML code below

**Alternative: Right-click Method**
- Right-click on `activity_main.xml` in the project tree
- Select "Open With" > "Text Editor"

**XML Content for activity_main.xml:**

```xml
<?xml version="1.0" encoding="utf-8"?>
<androidx.constraintlayout.widget.ConstraintLayout xmlns:android="http://schemas.android.com/apk/res/android"
    xmlns:app="http://schemas.android.com/apk/res/auto"
    xmlns:tools="http://schemas.android.com/tools"
    android:layout_width="match_parent"
    android:layout_height="match_parent"
    android:padding="16dp"
    tools:context=".MainActivity">

    <TextView
        android:id="@+id/titleText"
        android:layout_width="wrap_content"
        android:layout_height="wrap_content"
        android:text="ESP32 Motor Control"
        android:textSize="24sp"
        android:textStyle="bold"
        android:textColor="@android:color/black"
        app:layout_constraintTop_toTopOf="parent"
        app:layout_constraintStart_toStartOf="parent"
        app:layout_constraintEnd_toEndOf="parent"
        android:layout_marginTop="32dp" />

    <TextView
        android:id="@+id/statusText"
        android:layout_width="0dp"
        android:layout_height="wrap_content"
        android:text="Ready to connect..."
        android:textSize="16sp"
        android:textAlignment="center"
        android:background="#DDDDDD"
        android:padding="12dp"
        android:layout_marginTop="32dp"
        app:layout_constraintTop_toBottomOf="@id/titleText"
        app:layout_constraintStart_toStartOf="parent"
        app:layout_constraintEnd_toEndOf="parent" />

    <TextView
        android:id="@+id/wifiInfoText"
        android:layout_width="0dp"
        android:layout_height="wrap_content"
        android:text="Current WiFi: Not connected"
        android:textSize="14sp"
        android:padding="8dp"
        android:layout_marginTop="16dp"
        app:layout_constraintTop_toBottomOf="@id/statusText"
        app:layout_constraintStart_toStartOf="parent"
        app:layout_constraintEnd_toEndOf="parent" />

    <Button
        android:id="@+id/connectButton"
        android:layout_width="0dp"
        android:layout_height="wrap_content"
        android:text="Connect to ESP32"
        android:textSize="18sp"
        android:layout_marginTop="32dp"
        app:layout_constraintTop_toBottomOf="@id/wifiInfoText"
        app:layout_constraintStart_toStartOf="parent"
        app:layout_constraintEnd_toEndOf="parent" />

    <Button
        android:id="@+id/openWebButton"
        android:layout_width="0dp"
        android:layout_height="wrap_content"
        android:text="Open Web Interface"
        android:textSize="18sp"
        android:layout_marginTop="16dp"
        android:enabled="false"
        app:layout_constraintTop_toBottomOf="@id/connectButton"
        app:layout_constraintStart_toStartOf="parent"
        app:layout_constraintEnd_toEndOf="parent" />

    <ScrollView
        android:layout_width="0dp"
        android:layout_height="0dp"
        android:layout_marginTop="32dp"
        app:layout_constraintTop_toBottomOf="@id/openWebButton"
        app:layout_constraintStart_toStartOf="parent"
        app:layout_constraintEnd_toEndOf="parent"
        app:layout_constraintBottom_toBottomOf="parent">

        <TextView
            android:id="@+id/logText"
            android:layout_width="match_parent"
            android:layout_height="wrap_content"
            android:text="Activity Log:\n"
            android:textSize="12sp"
            android:fontFamily="monospace"
            android:background="@android:color/black"
            android:textColor="@android:color/white"
            android:padding="8dp" />
    </ScrollView>

</androidx.constraintlayout.widget.ConstraintLayout>
```

## Part 3: Implementing BLE Communication

### Step 5: Create the Main Activity Code

Create `app/src/main/java/com/billw/esp32motorcontrol/MainActivity.java`:

```java
package com.billw.esp32motorcontrol;

import android.Manifest;
import android.bluetooth.BluetoothAdapter;
import android.bluetooth.BluetoothDevice;
import android.bluetooth.BluetoothGatt;
import android.bluetooth.BluetoothGattCallback;
import android.bluetooth.BluetoothGattCharacteristic;
import android.bluetooth.BluetoothGattService;
import android.bluetooth.BluetoothManager;
import android.bluetooth.BluetoothProfile;
import android.bluetooth.le.BluetoothLeScanner;
import android.bluetooth.le.ScanCallback;
import android.bluetooth.le.ScanResult;
import android.content.Context;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.net.ConnectivityManager;
import android.net.Network;
import android.net.NetworkCapabilities;
import android.net.Uri;
import android.net.wifi.WifiInfo;
import android.net.wifi.WifiManager;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.util.Log;
import android.widget.Button;
import android.widget.TextView;
import android.widget.Toast;

import androidx.appcompat.app.AppCompatActivity;
import androidx.core.app.ActivityCompat;
import androidx.core.content.ContextCompat;

import com.google.gson.Gson;
import com.google.gson.JsonObject;

import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;
import java.util.UUID;

public class MainActivity extends AppCompatActivity {
    
    private static final String TAG = "ESP32MotorControl";
    private static final int PERMISSION_REQUEST_CODE = 1001;
    private static final long SCAN_TIMEOUT = 10000; // 10 seconds
    
    // ESP32 BLE Service and Characteristic UUIDs (from your ESP32 code)
    // Note: These UUIDs need to match your ESP32 BLE provisioning implementation
    private static final String BLE_SERVICE_UUID = "12345678-1234-1234-1234-123456789abc";
    private static final String BLE_CHAR_WIFI_UUID = "12345678-1234-1234-1234-123456789abd";
    private static final String BLE_CHAR_STATUS_UUID = "12345678-1234-1234-1234-123456789abe";
    
    // ESP32 Device Name (from your main.cpp: motorSettings.bleDeviceName = "GMT_Motor_BLE")
    private static final String ESP32_DEVICE_NAME = "GMT_Motor_BLE";
    
    // UI Elements
    private TextView statusText, wifiInfoText, logText;
    private Button connectButton, openWebButton;
    
    // BLE Components
    private BluetoothAdapter bluetoothAdapter;
    private BluetoothLeScanner bluetoothLeScanner;
    private BluetoothGatt bluetoothGatt;
    private BluetoothDevice esp32Device;
    
    // State Management
    private boolean isScanning = false;
    private boolean isConnected = false;
    private String esp32IpAddress = null;
    private Handler mainHandler;
    
    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_main);
        
        initializeViews();
        initializeBluetooth();
        checkPermissions();
        updateWifiInfo();
        
        mainHandler = new Handler(Looper.getMainLooper());
    }
    
    private void initializeViews() {
        statusText = findViewById(R.id.statusText);
        wifiInfoText = findViewById(R.id.wifiInfoText);
        logText = findViewById(R.id.logText);
        connectButton = findViewById(R.id.connectButton);
        openWebButton = findViewById(R.id.openWebButton);
        
        connectButton.setOnClickListener(v -> startConnectionProcess());
        openWebButton.setOnClickListener(v -> openWebInterface());
    }
    
    private void initializeBluetooth() {
        BluetoothManager bluetoothManager = (BluetoothManager) getSystemService(Context.BLUETOOTH_SERVICE);
        bluetoothAdapter = bluetoothManager.getAdapter();
        
        if (bluetoothAdapter == null) {
            showToast("Bluetooth not supported on this device");
            return;
        }
        
        if (!bluetoothAdapter.isEnabled()) {
            showToast("Please enable Bluetooth and restart the app");
            return;
        }
        
        bluetoothLeScanner = bluetoothAdapter.getBluetoothLeScanner();
        logMessage("Bluetooth initialized successfully");
    }
    
    private void checkPermissions() {
        List<String> permissionsNeeded = new ArrayList<>();
        
        String[] permissions = {
            Manifest.permission.BLUETOOTH,
            Manifest.permission.BLUETOOTH_ADMIN,
            Manifest.permission.ACCESS_COARSE_LOCATION,
            Manifest.permission.ACCESS_FINE_LOCATION,
            Manifest.permission.ACCESS_WIFI_STATE,
            Manifest.permission.ACCESS_NETWORK_STATE
        };
        
        // For Android 12+
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.S) {
            String[] newPermissions = {
                Manifest.permission.BLUETOOTH_SCAN,
                Manifest.permission.BLUETOOTH_CONNECT
            };
            for (String permission : newPermissions) {
                if (ContextCompat.checkSelfPermission(this, permission) != PackageManager.PERMISSION_GRANTED) {
                    permissionsNeeded.add(permission);
                }
            }
        }
        
        for (String permission : permissions) {
            if (ContextCompat.checkSelfPermission(this, permission) != PackageManager.PERMISSION_GRANTED) {
                permissionsNeeded.add(permission);
            }
        }
        
        if (!permissionsNeeded.isEmpty()) {
            ActivityCompat.requestPermissions(this, 
                permissionsNeeded.toArray(new String[0]), 
                PERMISSION_REQUEST_CODE);
        } else {
            logMessage("All permissions granted");
        }
    }
    
    private void updateWifiInfo() {
        WifiManager wifiManager = (WifiManager) getApplicationContext().getSystemService(Context.WIFI_SERVICE);
        WifiInfo wifiInfo = wifiManager.getConnectionInfo();
        
        if (wifiInfo != null && wifiInfo.getNetworkId() != -1) {
            String ssid = wifiInfo.getSSID();
            if (ssid != null) {
                ssid = ssid.replace("\"", ""); // Remove quotes
                wifiInfoText.setText("Current WiFi: " + ssid);
                logMessage("Connected to WiFi: " + ssid);
            }
        } else {
            wifiInfoText.setText("Current WiFi: Not connected");
            logMessage("No WiFi connection detected");
        }
    }
    
    private void startConnectionProcess() {
        if (isScanning || isConnected) {
            return;
        }
        
        updateStatus("Scanning for ESP32 device...");
        connectButton.setEnabled(false);
        startBleScan();
    }
    
    private void startBleScan() {
        if (bluetoothLeScanner == null) {
            updateStatus("Bluetooth scanner not available");
            connectButton.setEnabled(true);
            return;
        }
        
        isScanning = true;
        bluetoothLeScanner.startScan(scanCallback);
        logMessage("BLE scan started");
        
        // Stop scan after timeout
        mainHandler.postDelayed(() -> {
            if (isScanning) {
                stopBleScan();
                if (!isConnected) {
                    updateStatus("ESP32 device not found");
                    connectButton.setEnabled(true);
                }
            }
        }, SCAN_TIMEOUT);
    }
    
    private void stopBleScan() {
        if (isScanning && bluetoothLeScanner != null) {
            bluetoothLeScanner.stopScan(scanCallback);
            isScanning = false;
            logMessage("BLE scan stopped");
        }
    }
    
    private final ScanCallback scanCallback = new ScanCallback() {
        @Override
        public void onScanResult(int callbackType, ScanResult result) {
            BluetoothDevice device = result.getDevice();
            String deviceName = device.getName();
            
            // Look for your ESP32 device name (from your ESP32 code: GMT_Motor_BLE)
            if (deviceName != null && deviceName.equals(ESP32_DEVICE_NAME)) {
                logMessage("Found ESP32 device: " + deviceName);
                esp32Device = device;
                stopBleScan();
                connectToDevice();
            }
        }
        
        @Override
        public void onScanFailure(int errorCode) {
            logMessage("BLE scan failed with error: " + errorCode);
            isScanning = false;
            updateStatus("Scan failed");
            connectButton.setEnabled(true);
        }
    };
    
    private void connectToDevice() {
        if (esp32Device == null) {
            return;
        }
        
        updateStatus("Connecting to ESP32...");
        logMessage("Attempting to connect to: " + esp32Device.getAddress());
        
        bluetoothGatt = esp32Device.connectGatt(this, false, gattCallback);
    }
    
    private final BluetoothGattCallback gattCallback = new BluetoothGattCallback() {
        @Override
        public void onConnectionStateChange(BluetoothGatt gatt, int status, int newState) {
            if (newState == BluetoothProfile.STATE_CONNECTED) {
                logMessage("Connected to ESP32 GATT server");
                isConnected = true;
                runOnUiThread(() -> updateStatus("Connected! Discovering services..."));
                gatt.discoverServices();
            } else if (newState == BluetoothProfile.STATE_DISCONNECTED) {
                logMessage("Disconnected from ESP32 GATT server");
                isConnected = false;
                runOnUiThread(() -> {
                    updateStatus("Disconnected");
                    connectButton.setEnabled(true);
                    openWebButton.setEnabled(false);
                });
            }
        }
        
        @Override
        public void onServicesDiscovered(BluetoothGatt gatt, int status) {
            if (status == BluetoothGatt.GATT_SUCCESS) {
                logMessage("Services discovered successfully");
                runOnUiThread(() -> updateStatus("Services discovered. Sending WiFi credentials..."));
                sendWifiCredentials();
            } else {
                logMessage("Service discovery failed: " + status);
            }
        }
        
        @Override
        public void onCharacteristicWrite(BluetoothGatt gatt, BluetoothGattCharacteristic characteristic, int status) {
            if (status == BluetoothGatt.GATT_SUCCESS) {
                logMessage("Characteristic write successful");
                if (characteristic.getUuid().toString().equals(BLE_CHAR_WIFI_UUID)) {
                    runOnUiThread(() -> updateStatus("WiFi credentials sent. Waiting for connection..."));
                    // Start monitoring ESP32 status
                    startStatusMonitoring();
                }
            } else {
                logMessage("Characteristic write failed: " + status);
            }
        }
        
        @Override
        public void onCharacteristicRead(BluetoothGatt gatt, BluetoothGattCharacteristic characteristic, int status) {
            if (status == BluetoothGatt.GATT_SUCCESS) {
                String response = new String(characteristic.getValue(), StandardCharsets.UTF_8);
                logMessage("Status response: " + response);
                
                try {
                    Gson gson = new Gson();
                    JsonObject statusObj = gson.fromJson(response, JsonObject.class);
                    
                    if (statusObj.has("connected") && statusObj.get("connected").getAsBoolean()) {
                        if (statusObj.has("ip")) {
                            esp32IpAddress = statusObj.get("ip").getAsString();
                            runOnUiThread(() -> {
                                updateStatus("ESP32 connected to WiFi! IP: " + esp32IpAddress);
                                openWebButton.setEnabled(true);
                                connectButton.setText("Connected ✓");
                            });
                            logMessage("ESP32 WiFi connection successful. IP: " + esp32IpAddress);
                        }
                    }
                } catch (Exception e) {
                    logMessage("Error parsing status response: " + e.getMessage());
                }
            }
        }
    };
    
    private void sendWifiCredentials() {
        BluetoothGattService service = bluetoothGatt.getService(UUID.fromString(BLE_SERVICE_UUID));
        if (service == null) {
            logMessage("BLE service not found");
            return;
        }
        
        BluetoothGattCharacteristic wifiCharacteristic = 
            service.getCharacteristic(UUID.fromString(BLE_CHAR_WIFI_UUID));
        if (wifiCharacteristic == null) {
            logMessage("WiFi characteristic not found");
            return;
        }
        
        // Get current WiFi credentials
        WifiManager wifiManager = (WifiManager) getApplicationContext().getSystemService(Context.WIFI_SERVICE);
        WifiInfo wifiInfo = wifiManager.getConnectionInfo();
        
        if (wifiInfo == null || wifiInfo.getNetworkId() == -1) {
            runOnUiThread(() -> updateStatus("No WiFi connection to share"));
            return;
        }
        
        String ssid = wifiInfo.getSSID().replace("\"", "");
        // Note: Getting saved WiFi password requires system-level permissions
        // For demo purposes, you might need to ask user to input password
        String password = ""; // You'll need to implement password retrieval
        
        // Create JSON payload
        JsonObject wifiCredentials = new JsonObject();
        wifiCredentials.addProperty("ssid", ssid);
        wifiCredentials.addProperty("password", password);
        
        String jsonString = wifiCredentials.toString();
        byte[] data = jsonString.getBytes(StandardCharsets.UTF_8);
        
        wifiCharacteristic.setValue(data);
        boolean success = bluetoothGatt.writeCharacteristic(wifiCharacteristic);
        
        if (success) {
            logMessage("Sending WiFi credentials: " + ssid);
        } else {
            logMessage("Failed to send WiFi credentials");
        }
    }
    
    private void startStatusMonitoring() {
        // Poll ESP32 status every 3 seconds for 30 seconds
        Handler statusHandler = new Handler(Looper.getMainLooper());
        Runnable statusChecker = new Runnable() {
            int attempts = 0;
            final int maxAttempts = 10;
            
            @Override
            public void run() {
                if (attempts < maxAttempts && isConnected && esp32IpAddress == null) {
                    checkEsp32Status();
                    attempts++;
                    statusHandler.postDelayed(this, 3000);
                } else if (esp32IpAddress == null) {
                    runOnUiThread(() -> updateStatus("Timeout waiting for ESP32 WiFi connection"));
                }
            }
        };
        statusHandler.post(statusChecker);
    }
    
    private void checkEsp32Status() {
        BluetoothGattService service = bluetoothGatt.getService(UUID.fromString(BLE_SERVICE_UUID));
        if (service == null) return;
        
        BluetoothGattCharacteristic statusCharacteristic = 
            service.getCharacteristic(UUID.fromString(BLE_CHAR_STATUS_UUID));
        if (statusCharacteristic == null) return;
        
        bluetoothGatt.readCharacteristic(statusCharacteristic);
    }
    
    private void openWebInterface() {
        if (esp32IpAddress != null) {
            String url = "http://" + esp32IpAddress;
            Intent browserIntent = new Intent(Intent.ACTION_VIEW, Uri.parse(url));
            startActivity(browserIntent);
            logMessage("Opening web interface: " + url);
        } else {
            showToast("ESP32 IP address not available");
        }
    }
    
    private void updateStatus(String message) {
        statusText.setText(message);
        logMessage("Status: " + message);
    }
    
    private void logMessage(String message) {
        Log.d(TAG, message);
        runOnUiThread(() -> {
            String timestamp = java.text.DateFormat.getTimeInstance().format(new java.util.Date());
            String logEntry = "[" + timestamp + "] " + message + "\n";
            logText.append(logEntry);
        });
    }
    
    private void showToast(String message) {
        Toast.makeText(this, message, Toast.LENGTH_LONG).show();
    }
    
    @Override
    protected void onDestroy() {
        super.onDestroy();
        if (bluetoothGatt != null) {
            bluetoothGatt.close();
            bluetoothGatt = null;
        }
    }
}
```

## Part 4: Enhanced WiFi Password Handling

### Step 6: Create WiFi Password Input Dialog

Create a new file `WifiPasswordDialog.java`:

```java
package com.billw.esp32motorcontrol;

import android.app.Dialog;
import android.content.Context;
import android.view.View;
import android.widget.Button;
import android.widget.EditText;
import android.widget.TextView;

public class WifiPasswordDialog {
    
    public interface OnPasswordEnteredListener {
        void onPasswordEntered(String ssid, String password);
        void onCancelled();
    }
    
    public static void show(Context context, String ssid, OnPasswordEnteredListener listener) {
        Dialog dialog = new Dialog(context);
        dialog.setContentView(R.layout.dialog_wifi_password);
        dialog.setCancelable(true);
        
        TextView titleText = dialog.findViewById(R.id.titleText);
        TextView ssidText = dialog.findViewById(R.id.ssidText);
        EditText passwordEdit = dialog.findViewById(R.id.passwordEdit);
        Button confirmButton = dialog.findViewById(R.id.confirmButton);
        Button cancelButton = dialog.findViewById(R.id.cancelButton);
        
        titleText.setText("WiFi Password Required");
        ssidText.setText("Network: " + ssid);
        
        confirmButton.setOnClickListener(v -> {
            String password = passwordEdit.getText().toString().trim();
            if (password.length() > 0) {
                listener.onPasswordEntered(ssid, password);
                dialog.dismiss();
            }
        });
        
        cancelButton.setOnClickListener(v -> {
            listener.onCancelled();
            dialog.dismiss();
        });
        
        dialog.show();
    }
}
```

### Step 7: Create Password Dialog Layout

**Create the dialog layout file:**
Since you now have the `layout` folder created from Step 4:
1. Right-click on `app/src/main/res/layout/` folder
2. Select `New > Layout Resource File`
3. **File name**: `dialog_wifi_password`
4. **Root element**: `LinearLayout`
5. Click `OK`

**Edit the new file (dialog_wifi_password.xml):**

```xml
<?xml version="1.0" encoding="utf-8"?>
<LinearLayout xmlns:android="http://schemas.android.com/apk/res/android"
    android:layout_width="300dp"
    android:layout_height="wrap_content"
    android:orientation="vertical"
    android:padding="20dp">

    <TextView
        android:id="@+id/titleText"
        android:layout_width="match_parent"
        android:layout_height="wrap_content"
        android:text="WiFi Password Required"
        android:textSize="18sp"
        android:textStyle="bold"
        android:textAlignment="center"
        android:layout_marginBottom="16dp" />

    <TextView
        android:id="@+id/ssidText"
        android:layout_width="match_parent"
        android:layout_height="wrap_content"
        android:text="Network: YourWiFi"
        android:textSize="14sp"
        android:layout_marginBottom="16dp" />

    <EditText
        android:id="@+id/passwordEdit"
        android:layout_width="match_parent"
        android:layout_height="wrap_content"
        android:hint="Enter WiFi password"
        android:inputType="textPassword"
        android:layout_marginBottom="20dp" />

    <LinearLayout
        android:layout_width="match_parent"
        android:layout_height="wrap_content"
        android:orientation="horizontal">

        <Button
            android:id="@+id/cancelButton"
            android:layout_width="0dp"
            android:layout_height="wrap_content"
            android:layout_weight="1"
            android:text="Cancel"
            android:layout_marginEnd="8dp" />

        <Button
            android:id="@+id/confirmButton"
            android:layout_width="0dp"
            android:layout_height="wrap_content"
            android:layout_weight="1"
            android:text="Connect"
            android:layout_marginStart="8dp" />

    </LinearLayout>

</LinearLayout>
```

### Step 8: Update MainActivity for Password Dialog

Replace the `sendWifiCredentials()` method in `MainActivity.java`:

```java
private void sendWifiCredentials() {
    BluetoothGattService service = bluetoothGatt.getService(UUID.fromString(BLE_SERVICE_UUID));
    if (service == null) {
        logMessage("BLE service not found");
        return;
    }
    
    BluetoothGattCharacteristic wifiCharacteristic = 
        service.getCharacteristic(UUID.fromString(BLE_CHAR_WIFI_UUID));
    if (wifiCharacteristic == null) {
        logMessage("WiFi characteristic not found");
        return;
    }
    
    // Get current WiFi SSID
    WifiManager wifiManager = (WifiManager) getApplicationContext().getSystemService(Context.WIFI_SERVICE);
    WifiInfo wifiInfo = wifiManager.getConnectionInfo();
    
    if (wifiInfo == null || wifiInfo.getNetworkId() == -1) {
        runOnUiThread(() -> updateStatus("No WiFi connection to share"));
        return;
    }
    
    String ssid = wifiInfo.getSSID().replace("\"", "");
    
    // Show password dialog
    runOnUiThread(() -> {
        WifiPasswordDialog.show(this, ssid, new WifiPasswordDialog.OnPasswordEnteredListener() {
            @Override
            public void onPasswordEntered(String ssid, String password) {
                // Send credentials to ESP32
                sendCredentialsToEsp32(ssid, password, wifiCharacteristic);
            }
            
            @Override
            public void onCancelled() {
                updateStatus("WiFi password entry cancelled");
                connectButton.setEnabled(true);
            }
        });
    });
}

private void sendCredentialsToEsp32(String ssid, String password, BluetoothGattCharacteristic characteristic) {
    // Create JSON payload
    JsonObject wifiCredentials = new JsonObject();
    wifiCredentials.addProperty("ssid", ssid);
    wifiCredentials.addProperty("password", password);
    
    String jsonString = wifiCredentials.toString();
    byte[] data = jsonString.getBytes(StandardCharsets.UTF_8);
    
    characteristic.setValue(data);
    boolean success = bluetoothGatt.writeCharacteristic(characteristic);
    
    if (success) {
        logMessage("Sending WiFi credentials for: " + ssid);
        updateStatus("WiFi credentials sent to ESP32");
    } else {
        logMessage("Failed to send WiFi credentials");
        updateStatus("Failed to send credentials");
        connectButton.setEnabled(true);
    }
}
```

## Part 5: Building and Testing

### Step 9: Build the APK

**Finding the Build Options in Android Studio:**

Looking at your Android Studio interface, here are the different ways to build your app:

**Method 1: Top Menu Bar**
1. In the top menu bar (next to File, Edit, View, etc.), click on **"Build"**
2. From the dropdown menu, select:
   - **"Build Bundle(s) / APK(s)"** → **"Build APK(s)"** for debug APK
   - **"Generate Signed Bundle / APK"** for release APK

**Method 2: Gradle Panel (Recommended)**
1. On the right side of Android Studio, look for the **"Gradle"** tab (vertical text)
2. Click on it to expand the Gradle panel
3. Navigate to: **ESP32MotorControl** → **app** → **Tasks** → **build**
4. Double-click on **"assembleDebug"** to build debug APK
5. Or double-click on **"assembleRelease"** to build release APK

**Method 3: Terminal Commands**
1. At the bottom of Android Studio, click the **"Terminal"** tab
2. Run these commands:
   ```powershell
   # For Debug APK
   .\gradlew.bat assembleDebug
   
   # For Release APK
   .\gradlew.bat assembleRelease
   ```

**Method 4: Hammer Icon (Build Project)**
1. Look for the **hammer icon** 🔨 in the toolbar (usually near the run button ▶️)
2. This builds the project but doesn't generate an APK file
3. Use this to check for compilation errors

**Where to Find Your Built APK:**
After building, the APK will be located at:
- **Debug APK**: `app\build\outputs\apk\debug\app-debug.apk`
- **Release APK**: `app\build\outputs\apk\release\app-release.apk`

**Visual Guide for Your Interface:**
- **Top Menu**: File | Edit | View | Navigate | Code | Analyze | Refactor | **Build** | Run | Tools
- **Right Panel**: Look for "Gradle" tab (vertical text on the right edge)
- **Bottom Panel**: Terminal tab for command-line building

### Step 10: Install on Android Device

**Common Installation Issues and Solutions:**

**Issue 1: "Unknown Sources" or "Install Unknown Apps"**
1. **Android 8.0+ (API 26+):**
   - Go to Settings → Apps & notifications → Special app access → Install unknown apps
   - Find your file manager or browser → Allow from this source
   
2. **Older Android versions:**
   - Go to Settings → Security → Unknown sources → Enable

**Issue 2: "Package installer keeps stopping" or "App not installed"**
1. **Clear Package Installer cache:**
   - Settings → Apps → Package installer → Storage → Clear Cache
   - Try installing again

2. **Use different installation method:**
   - Try using a different file manager (ES File Explorer, Solid Explorer)
   - Try using ADB (see Method 3 below)

**Issue 3: "Parse error" or "There was a problem parsing the package"**
1. **Re-download/copy the APK** - file might be corrupted
2. **Check Android version compatibility** - APK requires Android 6.0+ (API 23)
3. **Free up storage space** - need at least 50MB free

**Issue 4: APK file not found or wrong location**
- APK location: `C:\Users\billw\AndroidStudioProjects\ESP32MotorControl\app\build\outputs\apk\debug\app-debug.apk`

**Installation Methods:**

**Method 1: Transfer APK to Device**
1. **Copy APK to your Android device:**
   - USB cable → Copy to Downloads folder
   - Google Drive/Dropbox → Download on device
   - Email to yourself → Download attachment

2. **Install on device:**
   - Open file manager → Navigate to Downloads
   - Tap on `app-debug.apk`
   - Allow installation from unknown sources if prompted
   - Tap "Install"

**Method 2: ADB Installation (Recommended)**
1. **Enable Developer Options on your Android device:**
   - Settings → About phone → Tap "Build number" 7 times
   - Go back → Developer options → Enable "USB Debugging"

2. **Connect device to PC via USB**

3. **Install using ADB:**
   ```powershell
   # Open PowerShell in the APK directory
   cd "C:\Users\billw\AndroidStudioProjects\ESP32MotorControl\app\build\outputs\apk\debug"
   
   # Install APK
   adb install app-debug.apk
   ```

**Method 3: Android Studio Direct Install**
1. **Connect Android device via USB**
2. **In Android Studio:** Run → Run 'app'
3. **Select your device** from the list
4. **App will install and launch automatically**

**Method 4: Wireless ADB (If USB doesn't work)**
1. **Connect Android device to same WiFi as PC**
2. **Enable Wireless debugging** (Android 11+):
   - Settings → Developer options → Wireless debugging → Enable
3. **In PowerShell:**
   ```powershell
   adb connect YOUR_DEVICE_IP:5555
   adb install app-debug.apk
   ```

**Troubleshooting Steps:**

1. **Check device compatibility:**
   - Android 6.0 (API 23) or higher required
   - Bluetooth LE support required

2. **Check file integrity:**
   - APK file size should be several MB
   - Try rebuilding: `.\gradlew.bat clean assembleDebug`

3. **Clear Android cache:**
   - Settings → Storage → Cached data → Clear

4. **Restart device** and try again

5. **Check available storage** - need at least 50MB free space

**Alternative: Create Release APK**
If debug APK has issues, try creating a release APK:
```powershell
.\gradlew.bat assembleRelease
```
Location: `app\build\outputs\apk\release\app-release-unsigned.apk`

### Step 11: Troubleshooting App Crashes (閃退問題)

**Common Crash Issues and Solutions:**

**Issue 1: App crashes on startup (應用程式啟動時閃退)**

**Cause 1: Missing layout files or incorrect package name**
1. **Check package name consistency:**
   - In `AndroidManifest.xml`: Should NOT have `package="..."` attribute
   - In `MainActivity.java`: Should be `package com.billw.esp32motorcontrol;`
   - In `build.gradle.kts`: Should have `namespace = "com.billw.esp32motorcontrol"`

2. **Verify layout files exist:**
   - `app/src/main/res/layout/activity_main.xml` ✅
   - `app/src/main/res/layout/dialog_wifi_password.xml` ✅

**Cause 2: Missing permissions**
Ensure these permissions are in `AndroidManifest.xml`:
```xml
<uses-permission android:name="android.permission.BLUETOOTH" />
<uses-permission android:name="android.permission.BLUETOOTH_ADMIN" />
<uses-permission android:name="android.permission.ACCESS_COARSE_LOCATION" />
<uses-permission android:name="android.permission.ACCESS_FINE_LOCATION" />
<uses-permission android:name="android.permission.BLUETOOTH_SCAN" />
<uses-permission android:name="android.permission.BLUETOOTH_CONNECT" />
```

**Cause 3: Activity not declared or incorrect theme**
Check `AndroidManifest.xml`:
```xml
<activity android:name=".MainActivity"
    android:exported="true">
    <intent-filter>
        <action android:name="android.intent.action.MAIN" />
        <category android:name="android.intent.category.LAUNCHER" />
    </intent-filter>
</activity>
```

**Debugging Steps:**

**Method 1: Check Logcat (查看錯誤日誌)**
1. **Connect device via USB with USB Debugging enabled**
2. **In Android Studio:**
   - View → Tool Windows → Logcat
   - Filter by your package name: `com.billw.esp32motorcontrol`
   - Install and run the app
   - Look for red error messages

**Method 2: ADB Logcat (命令行查看日誌)**
```powershell
# Connect device and run:
adb logcat | findstr "esp32motorcontrol"

# Or get all crash logs:
adb logcat | findstr "AndroidRuntime"
```

**Method 3: Create Minimal Test Version**
Create a simplified `MainActivity.java` for testing:

```java
package com.billw.esp32motorcontrol;

import android.app.Activity;
import android.os.Bundle;
import android.widget.TextView;

public class MainActivity extends Activity {
    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        
        // Create simple layout programmatically
        TextView textView = new TextView(this);
        textView.setText("ESP32 Motor Control - Test Version");
        textView.setTextSize(20);
        setContentView(textView);
    }
}
```

**Common Fixes:**

**Fix 1: Update AndroidManifest.xml**
Remove any `package="..."` attribute and ensure correct theme:
```xml
<application
    android:theme="@style/Theme.Material3.DayNight"
    android:label="ESP32 Motor Control">
```

**Fix 2: Check build.gradle.kts compatibility**
Ensure correct target SDK:
```kotlin
android {
    namespace = "com.billw.esp32motorcontrol"
    compileSdk = 34
    
    defaultConfig {
        applicationId = "com.billw.esp32motorcontrol"
        minSdk = 23
        targetSdk = 34
    }
}
```

**Fix 3: Add error handling to MainActivity**
Wrap `onCreate` in try-catch:
```java
@Override
protected void onCreate(Bundle savedInstanceState) {
    super.onCreate(savedInstanceState);
    try {
        setContentView(R.layout.activity_main);
        initializeViews();
        // ... rest of initialization
    } catch (Exception e) {
        e.printStackTrace();
        // Fallback: show simple text
        TextView errorView = new TextView(this);
        errorView.setText("Error: " + e.getMessage());
        setContentView(errorView);
    }
}
```

**Quick Test APK (最小測試版本)**
If main app keeps crashing, try building with minimal functionality:
1. Comment out all BLE-related code
2. Keep only basic UI
3. Test if basic app works
4. Gradually add features back

**Get Crash Details (獲取詳細錯誤信息)**
Run this command while app crashes:
```powershell
adb logcat -c && adb logcat > crash_log.txt
```
This will save crash details to `crash_log.txt` for analysis.

1. **Pre-test Setup:**
   - Ensure your ESP32 is powered and running the motor control firmware
   - Ensure your Android device has Bluetooth enabled
   - Connect your Android device to a WiFi network
   - Note the WiFi password you'll need to enter

2. **Test Steps:**

   **Step A: Launch App**
   - Open the ESP32 Motor Control app
   - Grant all requested permissions (Location, Bluetooth, etc.)
   - Verify the app shows your current WiFi network

   **Step B: Connect to ESP32**
   - Press "Connect to ESP32" button
   - Watch the status messages:
     - "Scanning for ESP32 device..."
     - "Found ESP32 device: GMT_Motor_BLE"
     - "Connecting to ESP32..."
     - "Connected! Discovering services..."

   **Step C: WiFi Provisioning**
   - When prompted, enter your WiFi password in the dialog
   - Press "Connect"
   - Monitor the status:
     - "WiFi credentials sent to ESP32"
     - "ESP32 connected to WiFi! IP: xxx.xxx.xxx.xxx"

   **Step D: Web Interface**
   - Press "Open Web Interface" button
   - Your device's browser should open automatically
   - You should see the ESP32 Motor Control web interface

3. **Expected Results:**
   - ESP32 LED should change from slow blink (BLE mode) to solid on (WiFi connected)
   - Serial monitor on ESP32 should show WiFi connection success
   - Web interface should be accessible and functional
   - Motor control should work through the web interface

### Step 12: Troubleshooting

**Common Issues and Solutions:**

1. **App crashes on startup:**
   - Check if all permissions are granted
   - Ensure device has Bluetooth LE support
   - Check Android version compatibility (minimum API 23)

2. **ESP32 not found:**
   - Verify ESP32 is in BLE provisioning mode
   - Check ESP32 device name matches "GMT_Motor_BLE"
   - Ensure ESP32 is within Bluetooth range (< 10 meters)

3. **WiFi connection fails:**
   - Double-check WiFi password
   - Ensure WiFi network is 2.4GHz (ESP32 doesn't support 5GHz)
   - Check if network has special characters or restrictions

4. **Web interface not accessible:**
   - Verify ESP32 IP address is correct
   - Check if device is on same WiFi network
   - Try accessing IP directly: `http://192.168.x.x`

5. **BLE connection issues:**
   - Restart Bluetooth on Android device
   - Clear app data and restart
   - Power cycle the ESP32

### Common Layout and File Issues:

1. **Layout files missing:**
   - If `activity_main.xml` doesn't exist, create it manually:
     - Right-click `app/src/main/res/layout/`
     - Select `New > Layout Resource File`
     - Name: `activity_main`, Root element: `ConstraintLayout`

2. **Project structure differences:**
   - In newer Android Studio versions, the project view might show files differently
   - Switch to "Project" view (not "Android" view) to see actual file structure
   - Look for files in: `app/src/main/res/layout/`

3. **Build errors after adding layouts:**
   - Clean and rebuild project: `Build > Clean Project`, then `Build > Rebuild Project`
   - If using Kotlin, make sure imports match your package name
   - Check that all resource IDs in your Java/Kotlin code match the XML layout IDs

4. **"Unresolved reference: android" error in build.gradle.kts:**
   - This means the plugins section is missing from your build.gradle.kts file
   - Add these lines at the very top of your `app/build.gradle.kts` file:
   ```kotlin
   plugins {
       id("com.android.application")
       id("org.jetbrains.kotlin.android")
   }
   ```
   - Save the file and sync the project (click "Sync Now" banner)
   - Alternative: Use regular Gradle syntax (build.gradle) instead of Kotlin DSL

5. **"resource style/AppTheme not found" error:**
   - This happens when the AndroidManifest.xml references a theme that doesn't exist
   - Change `android:theme="@style/AppTheme"` to `android:theme="@style/Theme.ESP32MotorControl"`
   - Or use the default Material theme: `android:theme="@style/Theme.Material3.DayNight"`
   - Also remove any `package="..."` line from AndroidManifest.xml (deprecated)

6. **ConstraintLayout attribute errors (auto: prefix not found):**
   - Errors like "attribute auto:layout_constraintEnd_toEndOf not found"
   - This happens when XML has wrong namespace prefix
   - Make sure your XML uses `app:` prefix for ConstraintLayout attributes, not `auto:`
   - Ensure XML declares: `xmlns:app="http://schemas.android.com/apk/res/auto"`
   - Replace `auto:layout_constraint*` with `app:layout_constraint*`

7. **"resource android:color/lighter_gray is private" error:**
   - Use `#DDDDDD` instead of `@android:color/lighter_gray`
   - Private Android resources cannot be accessed by apps

8. **Resource not found errors:**
   - Make sure layout file names use lowercase and underscores only
   - Verify that the `setContentView(R.layout.activity_main)` matches your XML filename
   - Check that all `findViewById()` calls use correct IDs from your layout

9. **Jetpack Compose vs Traditional Views conflict:**
   - Error: "Unresolved reference 'compose'" or "Unresolved reference 'setContent'"
   - This happens when project was created with Compose but tutorial uses traditional Views
   - **Solution 1**: Delete Compose files and dependencies, use traditional Views (recommended)
   - **Solution 2**: Convert tutorial code to Compose (advanced)
   - Remove these from build.gradle.kts if switching to Views:
     ```kotlin
     // Remove these Compose dependencies
     implementation("androidx.compose.ui:ui:...")
     implementation("androidx.activity:activity-compose:...")
     ```

### Alternative: Using Android Studio's Layout Editor

If you prefer a visual approach:
1. You can see the Layout Editor is already open in your screenshot
2. **To edit XML directly**: Click the **"Code"** tab at the bottom of the editor
3. **To use visual design**: Stay in the **"Design"** tab and drag components from the left panel
4. **To see both**: Click the **"Split"** tab to see design and code together

**Visual Design Method (if you prefer):**
1. In the Design view (currently shown), drag components from the Palette (left panel):
   - TextView (for titles and status)
   - Button (for connect and open web buttons)
   - ScrollView (for the log area)
2. Set properties in the Attributes panel (right side)
3. Switch to Code view to copy/paste the complex layout from the tutorial

**Recommended: Use Code View**
For this tutorial, it's easier to copy the complete XML layout code. Switch to the "Code" tab and replace all content with the provided XML.

### File Structure Verification

Your Android project should have this structure:
```
ESP32MotorControl/
├── app/
│   ├── src/
│   │   ├── main/
│   │   │   ├── java/
│   │   │   │   └── com/
│   │   │   │       └── billw/
│   │   │   │           └── esp32motorcontrol/
│   │   │   │               ├── MainActivity.java
│   │   │   │               └── WifiPasswordDialog.java
│   │   │   ├── res/
│   │   │   │   ├── layout/
│   │   │   │   │   ├── activity_main.xml
│   │   │   │   │   └── dialog_wifi_password.xml
│   │   │   │   └── values/
│   │   │   └── AndroidManifest.xml
│   │   └── build.gradle.kts
│   └── build.gradle.kts
```

### Step 13: Advanced Features (Optional)

**Adding Automatic WiFi Detection:**
```java
// Add to MainActivity.java
private void detectOpenWifiNetworks() {
    WifiManager wifiManager = (WifiManager) getApplicationContext().getSystemService(Context.WIFI_SERVICE);
    List<ScanResult> scanResults = wifiManager.getScanResults();
    
    for (ScanResult result : scanResults) {
        if (result.capabilities.contains("WPA") || result.capabilities.contains("WEP")) {
            // Secured network - need password
        } else {
            // Open network - no password needed
            String openSsid = result.SSID;
            // Can send this directly to ESP32
        }
    }
}
```

**Adding Connection Status Monitoring:**
```java
// Add periodic checks to ensure ESP32 is still accessible
private void startWebServerMonitoring() {
    Handler monitorHandler = new Handler(Looper.getMainLooper());
    Runnable healthCheck = new Runnable() {
        @Override
        public void run() {
            if (esp32IpAddress != null) {
                // Ping ESP32 web server
                new Thread(() -> {
                    try {
                        URL url = new URL("http://" + esp32IpAddress + "/api/status");
                        HttpURLConnection connection = (HttpURLConnection) url.openConnection();
                        connection.setConnectTimeout(5000);
                        int responseCode = connection.getResponseCode();
                        
                        runOnUiThread(() -> {
                            if (responseCode == 200) {
                                statusText.setText("ESP32 online ✓");
                            } else {
                                statusText.setText("ESP32 connection issue");
                            }
                        });
                    } catch (Exception e) {
                        runOnUiThread(() -> statusText.setText("ESP32 offline"));
                    }
                }).start();
                
                monitorHandler.postDelayed(this, 30000); // Check every 30 seconds
            }
        }
    };
    monitorHandler.postDelayed(healthCheck, 10000); // Start after 10 seconds
}
```

## Important Notes for Your Setup

### Project Type Detection
Your Android Studio project was created with **Jetpack Compose** (modern UI toolkit), but this tutorial uses traditional **Android Views**. Here are your options:

**Option 1: Convert to Traditional Views (Recommended)**
1. **Delete Compose files:**
   - Delete `MainActivity.kt` 
   - Delete the entire `ui` folder (`app/src/main/java/com/example/esp32motorcontrol/ui/`)
   
2. **Update build.gradle.kts** - Remove Compose dependencies:
   ```kotlin
   plugins {
       id("com.android.application")
       id("org.jetbrains.kotlin.android")
   }
   
   android {
       namespace = "com.billw.esp32motorcontrol"
       compileSdk = 34
   
       defaultConfig {
           applicationId = "com.billw.esp32motorcontrol"
           minSdk = 23
           targetSdk = 34
           versionCode = 1
           versionName = "1.0"
       }
   
       buildTypes {
           release {
               isMinifyEnabled = false
               proguardFiles(
                   getDefaultProguardFile("proguard-android-optimize.txt"),
                   "proguard-rules.pro"
               )
           }
       }
       
       compileOptions {
           sourceCompatibility = JavaVersion.VERSION_1_8
           targetCompatibility = JavaVersion.VERSION_1_8
       }
   }
   
   dependencies {
       implementation("androidx.appcompat:appcompat:1.6.1")
       implementation("com.google.android.material:material:1.10.0")
       implementation("androidx.constraintlayout:constraintlayout:2.1.4")
       
       // For JSON parsing
       implementation("com.google.code.gson:gson:2.10.1")
   }
   ```

3. **Create new MainActivity.java** as described in the tutorial

**Option 2: Use Java Instead**
If you prefer Java over Kotlin:
1. Follow the same steps above
2. Create `MainActivity.java` instead of `MainActivity.kt`
3. Use all the Java code from the tutorial

### ESP32 Configuration Matching
Your ESP32 is configured with:
- **BLE Device Name**: "GMT_Motor_BLE" (from main.cpp line 46)
- **Default Language**: "zh-CN" (Simplified Chinese)
- **Title**: "GMT Motor Control"
- **Subtitle**: "PWM Control & RPM Monitor"

### Windows Development Environment
Since you're using Windows with PowerShell:
- Use `.\gradlew.bat` instead of `./gradlew` for Gradle commands
- Use backslashes `\` for file paths in commands
- ADB commands should use appropriate path separators

### Testing with Your Current WiFi
Based on your ESP32 logs, you're currently using:
- **WiFi SSID**: "wang_home_2.4g" 
- Make sure your Android device is connected to the same network for testing

### Project Structure
Your Android project should be located at:
`C:\Users\billw\AndroidStudioProjects\ESP32MotorControl\`

This matches the Windows user environment shown in your screenshot.
- ✅ Automatically scans for and connects to your ESP32 BLE device
- ✅ Prompts for and sends WiFi credentials securely
- ✅ Monitors ESP32 WiFi connection status
- ✅ Automatically opens the web interface once connected
- ✅ Provides detailed logging and status updates

- ✅ Automatically scans for and connects to your ESP32 BLE device
- ✅ Prompts for and sends WiFi credentials securely
- ✅ Monitors ESP32 WiFi connection status
- ✅ Automatically opens the web interface once connected
- ✅ Provides detailed logging and status updates

The app streamlines the ESP32 setup process and provides a seamless user experience for controlling your motor system. The tutorial includes all necessary code, layouts, permissions, and testing procedures to get you up and running quickly with your Windows development environment.