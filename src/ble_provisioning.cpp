#include "ble_provisioning.h"
#include <WiFi.h>

// Global instance
BLEProvisioning bleProvisioning;

BLEProvisioning::BLEProvisioning() 
    : pServer(nullptr), pService(nullptr), pSSIDCharacteristic(nullptr), 
      pPasswordCharacteristic(nullptr), pStatusCharacteristic(nullptr),
      currentState(BLE_IDLE), deviceConnected(false), oldDeviceConnected(false),
      lastStateChange(0), wifiSSID(""), wifiPassword(""), statusMessage("") {
}

BLEProvisioning::~BLEProvisioning() {
    end();
}

bool BLEProvisioning::begin() {
    Serial.println("🔵 Initializing BLE Provisioning...");
    
    try {
        // Initialize BLE Device
        BLEDevice::init(BLE_DEVICE_NAME);
        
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
        Serial.printf("📱 Device Name: %s\n", BLE_DEVICE_NAME);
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
    pPasswordCharacteristic->addDescriptor(new BLE2902());
    pPasswordCharacteristic->setValue(std::string("WAITING")); // Initial status
    
    // Create Status Characteristic (additional status reading)
    pStatusCharacteristic = pService->createCharacteristic(
        BLE_STATUS_CHAR_UUID,
        BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY
    );
    pStatusCharacteristic->setCallbacks(new BLEProvisioningCharacteristicCallbacks(this, "STATUS"));
    pStatusCharacteristic->addDescriptor(new BLE2902());
    pStatusCharacteristic->setValue(std::string("WAITING")); // Initial status
    
    // Start the service
    pService->start();
    Serial.printf("✅ BLE Service started with UUID: %s\n", BLE_SERVICE_UUID);
    Serial.println("📝 Protocol: Send 'SSID:your_network' and 'PASS:your_password' to RX characteristic");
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
    if (pStatusCharacteristic) {
        pStatusCharacteristic->setValue(std::string(statusMessage.c_str()));
        if (deviceConnected) {
            pStatusCharacteristic->notify();
        }
    }
    
    // Also update TX characteristic for Nordic UART compatibility
    if (pPasswordCharacteristic) {
        pPasswordCharacteristic->setValue(std::string(statusMessage.c_str()));
        if (deviceConnected) {
            pPasswordCharacteristic->notify();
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
    Serial.println("📱 BLE client connected");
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
        
        // Parse command protocol: "SSID:network_name" or "PASS:password"
        if (value.startsWith("SSID:")) {
            pProvisioning->wifiSSID = value.substring(5); // Remove "SSID:" prefix
            Serial.printf("📡 WiFi SSID set to: %s\n", pProvisioning->wifiSSID.c_str());
            
            // Send acknowledgment via TX characteristic
            pProvisioning->pPasswordCharacteristic->setValue(std::string("SSID_RECEIVED"));
            pProvisioning->pPasswordCharacteristic->notify();
            
        } else if (value.startsWith("PASS:")) {
            pProvisioning->wifiPassword = value.substring(5); // Remove "PASS:" prefix
            String maskedPassword = "";
            for (int i = 0; i < pProvisioning->wifiPassword.length(); i++) {
                maskedPassword += "*";
            }
            Serial.printf("🔐 WiFi Password set: %s\n", maskedPassword.c_str());
            
            // Send acknowledgment via TX characteristic  
            pProvisioning->pPasswordCharacteristic->setValue(std::string("PASS_RECEIVED"));
            pProvisioning->pPasswordCharacteristic->notify();
            
            // Check if we have both SSID and password
            if (!pProvisioning->wifiSSID.isEmpty() && !pProvisioning->wifiPassword.isEmpty()) {
                pProvisioning->updateState(BLE_CREDENTIALS_RECEIVED);
            }
        } else {
            Serial.printf("❌ Invalid format. Use 'SSID:your_network' or 'PASS:your_password'\n");
            pProvisioning->pPasswordCharacteristic->setValue(std::string("ERROR:Invalid format. Use SSID:network or PASS:password"));
            pProvisioning->pPasswordCharacteristic->notify();
        }
    }
}

void BLEProvisioningCharacteristicCallbacks::onRead(BLECharacteristic* pCharacteristic) {
    if (characteristicType == "TX" || characteristicType == "STATUS") {
        Serial.printf("📖 Status read: %s\n", pProvisioning->statusMessage.c_str());
    } else if (characteristicType == "RX") {
        Serial.println("📖 RX characteristic read (for writing only)");
    }
}