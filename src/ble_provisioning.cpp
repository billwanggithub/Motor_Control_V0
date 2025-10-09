#include "ble_provisioning.h"
#include <WiFi.h>

// Global instance
BLEProvisioning bleProvisioning;

BLEProvisioning::BLEProvisioning() 
    : pServer(nullptr), pService(nullptr), pSSIDCharacteristic(nullptr), 
      pPasswordCharacteristic(nullptr), pStatusCharacteristic(nullptr),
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
        pSSIDCharacteristic = nullptr;
        pPasswordCharacteristic = nullptr;
        pStatusCharacteristic = nullptr;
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
            // Auto-transition to complete after 5 seconds
            if (currentTime - lastStateChange > 5000) {
                updateState(BLE_PROVISIONING_COMPLETE);
                if (onProvisioningComplete) {
                    onProvisioningComplete();
                }
            }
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
    
    // Create RX Characteristic (for receiving SSID and Password)
    pSSIDCharacteristic = pService->createCharacteristic(
        BLE_SSID_CHAR_UUID,
        BLECharacteristic::PROPERTY_WRITE
    );
    pSSIDCharacteristic->setCallbacks(new BLEProvisioningCharacteristicCallbacks(this, "RX"));
    
    // Create TX Characteristic (for sending status updates)
    pPasswordCharacteristic = pService->createCharacteristic(
        BLE_PASSWORD_CHAR_UUID,
        BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY
    );
    pPasswordCharacteristic->setCallbacks(new BLEProvisioningCharacteristicCallbacks(this, "TX"));
    
    // Add CCCD descriptor for notifications - ESP32 automatically handles WRITE permissions for CCCD
    pPasswordCharacteristic->addDescriptor(new BLE2902());
    pPasswordCharacteristic->setValue(std::string("WAITING")); // Initial status
    
    // Create Status Characteristic (additional status reading)
    pStatusCharacteristic = pService->createCharacteristic(
        BLE_STATUS_CHAR_UUID,
        BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY
    );
    pStatusCharacteristic->setCallbacks(new BLEProvisioningCharacteristicCallbacks(this, "STATUS"));
    
    // Add CCCD descriptor for notifications - ESP32 automatically handles WRITE permissions for CCCD
    pStatusCharacteristic->addDescriptor(new BLE2902());
    pStatusCharacteristic->setValue(std::string("WAITING")); // Initial status
    
    // Start the service
    pService->start();
    Serial.printf("✅ BLE Service started with UUID: %s\n", BLE_SERVICE_UUID);
    Serial.println("📝 Protocol: Send 'ssid:password' to RX characteristic");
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
                statusMessage = "SUCCESS:" + WiFi.localIP().toString();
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
    
    if (pStatusCharacteristic) {
        pStatusCharacteristic->setValue(std::string(statusMessage.c_str()));
        if (deviceConnected) {
            pStatusCharacteristic->notify();
            Serial.println("Status characteristic notified");
        }
    }
    
    // Also update TX characteristic for Nordic UART compatibility
    if (pPasswordCharacteristic) {
        pPasswordCharacteristic->setValue(std::string(statusMessage.c_str()));
        Serial.printf("TX characteristic value set to: %s\n", statusMessage.c_str());
        if (deviceConnected) {
            pPasswordCharacteristic->notify();
            Serial.println("TX characteristic notified: " + statusMessage);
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
    
    if (characteristicType == "RX") {
        Serial.printf("📡 Received: %s\n", value.c_str());
        
        // Parse simple format: "ssid:password"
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
            
            // Send immediate acknowledgment via TX characteristic
            Serial.println("Sending CREDENTIALS_RECEIVED response...");
            if (pProvisioning->pPasswordCharacteristic) {
                pProvisioning->pPasswordCharacteristic->setValue(std::string("CREDENTIALS_RECEIVED"));
                // Always try to notify, but don't depend on it for functionality
                pProvisioning->pPasswordCharacteristic->notify();
                Serial.println("TX characteristic updated with CREDENTIALS_RECEIVED");
            }
            
            // Trigger WiFi connection
            pProvisioning->updateState(BLE_CREDENTIALS_RECEIVED);
            
        } else {
            Serial.printf("❌ Invalid format. Use 'ssid:password'\n");
            if (pProvisioning->pPasswordCharacteristic) {
                pProvisioning->pPasswordCharacteristic->setValue(std::string("ERROR:Use format ssid:password"));
                pProvisioning->pPasswordCharacteristic->notify();
                Serial.println("TX characteristic updated with ERROR message");
            }
        }
    }
}

void BLEProvisioningCharacteristicCallbacks::onRead(BLECharacteristic* pCharacteristic) {
    Serial.printf("📖 %s characteristic read\n", characteristicType.c_str());
    
    if (characteristicType == "TX") {
        // Ensure the current status is always available when read
        std::string currentValue = pProvisioning->statusMessage.c_str();
        pCharacteristic->setValue(currentValue);
        Serial.printf("📖 TX read response: '%s' (length: %d)\n", currentValue.c_str(), currentValue.length());
    } else if (characteristicType == "STATUS") {
        std::string currentValue = pProvisioning->statusMessage.c_str();
        pCharacteristic->setValue(currentValue);
        Serial.printf("📖 Status read: '%s' (length: %d)\n", currentValue.c_str(), currentValue.length());
    } else if (characteristicType == "RX") {
        Serial.println("📖 RX characteristic read (for writing only)");
    }
}