#include "ble_provisioning.h"
#include <WiFi.h>

// 外部函數聲明（定義於 main.cpp）
extern void setLEDBrightness(uint8_t brightness);
extern void setupWiFiAP();
extern void stopWiFiAP();
extern bool apModeActive;

// Global instance
BLEProvisioning bleProvisioning;

BLEProvisioning::BLEProvisioning() 
    : pServer(nullptr), pService(nullptr), pControlCharacteristic(nullptr),
      currentState(BLE_IDLE), deviceConnected(false), oldDeviceConnected(false),
      lastStateChange(0), wifiSSID(""), wifiPassword(""), statusMessage(""), deviceName("") {
}

BLEProvisioning::~BLEProvisioning() {
    end();
}

bool BLEProvisioning::begin(const String& deviceName) {
    Serial.println("🔵 Initializing BLE Provisioning...");
    
    // Store device name
    this->deviceName = deviceName;
    
    try {
        // Initialize BLE Device
        BLEDevice::init(deviceName.c_str());
        
        // Setup BLE Server and Service
        setupBLEServer();
        setupBLEService();
        
        // Start advertising
        BLEAdvertising* pAdvertising = BLEDevice::getAdvertising();
        pAdvertising->addServiceUUID(BLE_SERVICE_UUID);
        pAdvertising->setScanResponse(true);
        pAdvertising->setMinPreferred(0x06);  // Functions that help with iPhone connections issue
        pAdvertising->setMaxPreferred(0x12);
        
        Serial.printf("🔍 Adding service to advertising: %s\n", BLE_SERVICE_UUID);
        BLEDevice::startAdvertising();
        
        Serial.println("📡 BLE Advertising started");
        updateState(BLE_WAITING_CREDENTIALS);
        
        Serial.printf("✅ BLE Provisioning started successfully\n");
        Serial.printf("📱 Device Name: %s\n", deviceName.c_str());
        Serial.printf("🔍 Service UUID: %s\n", BLE_SERVICE_UUID);
        Serial.println("🎯 Ready to receive WiFi credentials via BLE");
        
        return true;
    } catch (const std::exception& e) {
        Serial.printf("❌ BLE Provisioning initialization failed: %s\n", e.what());
        return false;
    }
}

void BLEProvisioning::end() {
    if (pServer) {
        pServer->getAdvertising()->stop();
        BLEDevice::deinit(false);
        pServer = nullptr;
        pService = nullptr;
        pControlCharacteristic = nullptr;
    }
    updateState(BLE_IDLE);
    Serial.println("🔵 BLE Provisioning stopped");
}

void BLEProvisioning::loop() {
    // Handle BLE connection state changes
    if (!deviceConnected && oldDeviceConnected) {
        delay(500); // Give the bluetooth stack time to get ready
        pServer->startAdvertising(); // Restart advertising
        Serial.println("📱 BLE client disconnected, restarting advertising");
        oldDeviceConnected = deviceConnected;
    }
    
    if (deviceConnected && !oldDeviceConnected) {
        Serial.println("📱 BLE client connected");
        oldDeviceConnected = deviceConnected;
    }
    
    // Handle state timeouts
    unsigned long currentTime = millis();
    
    switch (currentState) {
        case BLE_WAITING_CREDENTIALS:
            // Check for timeout (optional - could implement auto-restart)
            break;
            
        case BLE_CREDENTIALS_RECEIVED:
            // Automatically trigger WiFi connection attempt
            if (currentTime - lastStateChange > 1000) { // 1 second delay
                if (onCredentialsReceived) {
                    updateState(BLE_WIFI_CONNECTING);
                    onCredentialsReceived(wifiSSID, wifiPassword);
                }
            }
            break;
            
        case BLE_WIFI_CONNECTING:
            // Timeout for WiFi connection (30 seconds)
            if (currentTime - lastStateChange > 30000) {
                setConnectionStatus(false, "Connection timeout");
            }
            break;
            
        case BLE_WIFI_CONNECTED:
            // Wait for manual web server start command instead of auto-starting
            if (currentTime - lastStateChange > 2000) {  // 2 second delay to settle
                updateState(BLE_WAITING_WEB_START);
            }
            break;
            
        case BLE_WAITING_WEB_START:
            // Stay in this state until "START_WEB" command is received
            break;
            
        case BLE_WIFI_FAILED:
            // Stay in failed state until manual reset or new credentials
            break;
            
        case BLE_PROVISIONING_COMPLETE:
            // Provisioning complete - main app should handle BLE shutdown
            break;
            
        default:
            break;
    }
}

void BLEProvisioning::setupBLEServer() {
    pServer = BLEDevice::createServer();
    pServer->setCallbacks(new BLEProvisioningServerCallbacks(this));
}

void BLEProvisioning::setupBLEService() {
    // Create BLE Service
    pService = pServer->createService(BLE_SERVICE_UUID);
    
    // Create single control characteristic for both read status and write commands (as per specification)
    pControlCharacteristic = pService->createCharacteristic(
        BLE_CONTROL_CHAR_UUID,
        BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_NOTIFY
    );
    pControlCharacteristic->setCallbacks(new BLEProvisioningCharacteristicCallbacks(this, "CONTROL"));
    
    // Add CCCD descriptor for notifications
    pControlCharacteristic->addDescriptor(new BLE2902());
    pControlCharacteristic->setValue(std::string("WAITING")); // Initial status
    
    // Start the service
    pService->start();
    Serial.printf("✅ BLE Service started with UUID: %s\n", BLE_SERVICE_UUID);
    Serial.println("📝 Protocol: Send 'ssid:password' to control characteristic or 'START_WEB' to start web server");
}

void BLEProvisioning::updateState(BLEProvisioningState newState) {
    if (currentState != newState) {
        currentState = newState;
        lastStateChange = millis();
        
        // Update status message based on state
        switch (newState) {
            case BLE_IDLE:
                statusMessage = "IDLE";
                break;
            case BLE_WAITING_CREDENTIALS:
                statusMessage = "WAITING";
                break;
            case BLE_CREDENTIALS_RECEIVED:
                statusMessage = "CREDENTIALS_RECEIVED";
                break;
            case BLE_WIFI_CONNECTING:
                statusMessage = "CONNECTING";
                break;
            case BLE_WIFI_CONNECTED:
                statusMessage = "WIFI_CONNECTED:" + WiFi.localIP().toString();
                break;
            case BLE_WAITING_WEB_START:
                statusMessage = "READY_FOR_WEB:" + WiFi.localIP().toString();
                break;
            case BLE_WIFI_FAILED:
                // statusMessage set by setConnectionStatus
                break;
            case BLE_PROVISIONING_COMPLETE:
                statusMessage = "COMPLETE:" + WiFi.localIP().toString();
                break;
        }
        
        updateStatusCharacteristic();
        
        Serial.printf("🔵 BLE State: %s\n", statusMessage.c_str());
    }
}

void BLEProvisioning::updateStatusCharacteristic() {
    String debugMsg = "Updating status: " + statusMessage;
    Serial.println(debugMsg);
    
    if (pControlCharacteristic) {
        pControlCharacteristic->setValue(std::string(statusMessage.c_str()));
        if (deviceConnected) {
            pControlCharacteristic->notify();
            Serial.println("Control characteristic notified with status: " + statusMessage);
        }
    }
}

void BLEProvisioning::setConnectionStatus(bool success, const String& message) {
    if (success) {
        updateState(BLE_WIFI_CONNECTED);
    } else {
        updateState(BLE_WIFI_FAILED);
        if (!message.isEmpty()) {
            statusMessage = "FAILED:" + message;
        } else {
            statusMessage = "FAILED:Unknown error";
        }
        updateStatusCharacteristic();
    }
}

// BLE Server Callbacks Implementation
void BLEProvisioningServerCallbacks::onConnect(BLEServer* pServer) {
    pProvisioning->deviceConnected = true;
    Serial.println("📱 BLE client connected - device ready for communication");
}

void BLEProvisioningServerCallbacks::onDisconnect(BLEServer* pServer) {
    pProvisioning->deviceConnected = false;
    Serial.println("📱 BLE client disconnected");
}

// BLE Characteristic Callbacks Implementation
void BLEProvisioningCharacteristicCallbacks::onWrite(BLECharacteristic* pCharacteristic) {
    std::string stdValue = pCharacteristic->getValue();
    String value = String(stdValue.c_str());
    
    if (characteristicType == "CONTROL") {
        Serial.printf("📡 Received command: %s\n", value.c_str());
        
        if (value == "START_WEB") {
            // Handle web server start command
            if (pProvisioning->currentState == BLE_WAITING_WEB_START) {
                Serial.println("🌐 Web server start command received");
                pProvisioning->updateState(BLE_PROVISIONING_COMPLETE);
                
                // Send acknowledgment with IP address
                String response = "WEB_STARTED:" + WiFi.localIP().toString();
                pCharacteristic->setValue(std::string(response.c_str()));
                pCharacteristic->notify();
                
                if (pProvisioning->onWebServerStart) {
                    pProvisioning->onWebServerStart();
                }
                
                if (pProvisioning->onProvisioningComplete) {
                    pProvisioning->onProvisioningComplete();
                }
            } else {
                String response = "ERROR:Not ready for web server start";
                pCharacteristic->setValue(std::string(response.c_str()));
                pCharacteristic->notify();
            }
        } else if (value == "IP") {
            // Handle IP address request command
            if (WiFi.status() == WL_CONNECTED) {
                String response = WiFi.localIP().toString();
                pCharacteristic->setValue(std::string(response.c_str()));
                pCharacteristic->notify();
                Serial.printf("📡 IP address requested via BLE: %s\n", response.c_str());
            } else {
                String response = "ERROR:WiFi not connected";
                pCharacteristic->setValue(std::string(response.c_str()));
                pCharacteristic->notify();
                Serial.println("❌ IP requested but WiFi not connected");
            }
        } else if (value == "VER") {
            // Handle firmware version request command
            String response = "VERSION:" + pProvisioning->getFirmwareVersion();
            pCharacteristic->setValue(std::string(response.c_str()));
            pCharacteristic->notify();
            Serial.printf("📡 Firmware version requested via BLE: %s\n", pProvisioning->getFirmwareVersion().c_str());
        } else if (value.startsWith("LED:")) {
            // Handle LED brightness command format: "LED:value" (0-255)
            String brightnessStr = value.substring(4);  // 取得 "LED:" 之後的數值
            int brightness = brightnessStr.toInt();

            if (brightness >= 0 && brightness <= 255) {
                setLEDBrightness((uint8_t)brightness);
                String response = "LED_BRIGHTNESS:" + String(brightness);
                pCharacteristic->setValue(std::string(response.c_str()));
                pCharacteristic->notify();
                Serial.printf("💡 LED brightness set via BLE: %d/255\n", brightness);
            } else {
                String response = "ERROR:Invalid brightness range (0-255)";
                pCharacteristic->setValue(std::string(response.c_str()));
                pCharacteristic->notify();
                Serial.printf("❌ Invalid LED brightness value: %d\n", brightness);
            }
        } else if (value.startsWith("AP:")) {
            // Handle AP mode command format: "AP:ON" or "AP:OFF" or "AP:STATUS"
            String apCommand = value.substring(3);  // 取得 "AP:" 之後的命令
            apCommand.toUpperCase();

            if (apCommand == "ON") {
                if (!apModeActive) {
                    setupWiFiAP();
                    String response = "AP_MODE:STARTED";
                    pCharacteristic->setValue(std::string(response.c_str()));
                    pCharacteristic->notify();
                    Serial.println("📡 AP mode started via BLE");
                } else {
                    String response = "AP_MODE:ALREADY_ACTIVE";
                    pCharacteristic->setValue(std::string(response.c_str()));
                    pCharacteristic->notify();
                    Serial.println("⚠️  AP mode already active");
                }
            } else if (apCommand == "OFF") {
                if (apModeActive) {
                    stopWiFiAP();
                    String response = "AP_MODE:STOPPED";
                    pCharacteristic->setValue(std::string(response.c_str()));
                    pCharacteristic->notify();
                    Serial.println("📡 AP mode stopped via BLE");
                } else {
                    String response = "AP_MODE:NOT_ACTIVE";
                    pCharacteristic->setValue(std::string(response.c_str()));
                    pCharacteristic->notify();
                    Serial.println("⚠️  AP mode not active");
                }
            } else if (apCommand == "STATUS") {
                String response = apModeActive ?
                    "AP_MODE:ACTIVE:" + WiFi.softAPIP().toString() :
                    "AP_MODE:INACTIVE";
                pCharacteristic->setValue(std::string(response.c_str()));
                pCharacteristic->notify();
                Serial.printf("📡 AP status requested via BLE: %s\n", response.c_str());
            } else {
                String response = "ERROR:Invalid AP command (use ON/OFF/STATUS)";
                pCharacteristic->setValue(std::string(response.c_str()));
                pCharacteristic->notify();
                Serial.printf("❌ Invalid AP command: %s\n", apCommand.c_str());
            }
        } else {
            // Parse WiFi credentials format: "ssid:password"
            int colonIndex = value.indexOf(':');
            if (colonIndex > 0) {
                pProvisioning->wifiSSID = value.substring(0, colonIndex);
                pProvisioning->wifiPassword = value.substring(colonIndex + 1);
                
                Serial.printf("📡 WiFi SSID: %s\n", pProvisioning->wifiSSID.c_str());
                
                // Create masked password for logging
                String maskedPassword = "";
                for (int i = 0; i < pProvisioning->wifiPassword.length(); i++) {
                    maskedPassword += "*";
                }
                Serial.printf("🔐 WiFi Password: %s\n", maskedPassword.c_str());
                
                // Send credentials feedback as specified: "BLE will feedback the SSID, password after send SSID and password"
                String response = "RECEIVED:" + pProvisioning->wifiSSID + ":" + maskedPassword;
                pCharacteristic->setValue(std::string(response.c_str()));
                pCharacteristic->notify();
                Serial.println("Sent credentials feedback: " + response);
                
                // Trigger WiFi connection
                pProvisioning->updateState(BLE_CREDENTIALS_RECEIVED);
                
            } else {
                Serial.printf("❌ Invalid format. Use 'ssid:password', 'START_WEB', 'IP', 'VER', 'LED:value', or 'AP:ON/OFF/STATUS'\n");
                String response = "ERROR:Use format 'ssid:password', 'START_WEB', 'IP', 'VER', 'LED:value', or 'AP:ON/OFF/STATUS'";
                pCharacteristic->setValue(std::string(response.c_str()));
                pCharacteristic->notify();
            }
        }
    }
}

void BLEProvisioningCharacteristicCallbacks::onRead(BLECharacteristic* pCharacteristic) {
    Serial.printf("📖 %s characteristic read\n", characteristicType.c_str());
    
    if (characteristicType == "CONTROL") {
        // Ensure the current status is always available when read
        std::string currentValue = pProvisioning->statusMessage.c_str();
        pCharacteristic->setValue(currentValue);
        Serial.printf("📖 Control read response: '%s' (length: %d)\n", currentValue.c_str(), currentValue.length());
    }
}