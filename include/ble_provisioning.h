#pragma once

#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

// BLE Service and Characteristic UUIDs (Single characteristic for read/write as per spec)
#define BLE_SERVICE_UUID           "6e400001-b5a3-f393-e0a9-e50e24dcca9e"
#define BLE_CONTROL_CHAR_UUID      "6e400002-b5a3-f393-e0a9-e50e24dcca9e"  // Single characteristic for read status and write commands

// BLE Device Name
#define BLE_DEVICE_NAME            "ESP32-Motor-Control"

// BLE Provisioning States
enum BLEProvisioningState {
    BLE_IDLE,
    BLE_WAITING_CREDENTIALS,
    BLE_CREDENTIALS_RECEIVED,
    BLE_WIFI_CONNECTING,
    BLE_WIFI_CONNECTED,
    BLE_WIFI_FAILED,
    BLE_WAITING_WEB_START,        // New state: waiting for web server start command
    BLE_PROVISIONING_COMPLETE
};

class BLEProvisioning {
public:
    BLEProvisioning();
    ~BLEProvisioning();
    
    // Setup and initialization
    bool begin(const String& deviceName = "ESP32-Motor-Control");
    void end();
    
    // Main loop processing
    void loop();
    
    // Status and state management
    BLEProvisioningState getState() { return currentState; }
    bool isCredentialsReceived() { return currentState >= BLE_CREDENTIALS_RECEIVED; }
    bool isProvisioningComplete() { return currentState == BLE_PROVISIONING_COMPLETE; }
    bool isDeviceConnected() { return deviceConnected; }
    
    // WiFi credentials
    String getSSID() { return wifiSSID; }
    String getPassword() { return wifiPassword; }
    
    // Status feedback
    void setConnectionStatus(bool success, const String& message = "");
    
    // Callbacks for main application
    void setOnCredentialsReceived(std::function<void(String, String)> callback) { onCredentialsReceived = callback; }
    void setOnProvisioningComplete(std::function<void()> callback) { onProvisioningComplete = callback; }
    void setOnWebServerStart(std::function<void()> callback) { onWebServerStart = callback; }  // New callback

    // Firmware version support
    void setFirmwareVersion(const String& version) { firmwareVersion = version; }
    String getFirmwareVersion() { return firmwareVersion; }

private:
    BLEServer* pServer;
    BLEService* pService;
    BLECharacteristic* pControlCharacteristic;  // Single characteristic for read/write
    
    BLEProvisioningState currentState;
    String wifiSSID;
    String wifiPassword;
    String statusMessage;
    String deviceName;
    String firmwareVersion;
    
    bool deviceConnected;
    bool oldDeviceConnected;
    unsigned long lastStateChange;
    
    // Callbacks
    std::function<void(String, String)> onCredentialsReceived;
    std::function<void()> onProvisioningComplete;
    std::function<void()> onWebServerStart;  // New callback
    
    // Internal methods
    void setupBLEServer();
    void setupBLEService();
    void updateState(BLEProvisioningState newState);
    void updateStatusCharacteristic();
    
    friend class BLEProvisioningServerCallbacks;
    friend class BLEProvisioningCharacteristicCallbacks;
};

// BLE Server Callbacks
class BLEProvisioningServerCallbacks : public BLEServerCallbacks {
public:
    BLEProvisioningServerCallbacks(BLEProvisioning* provisioning) : pProvisioning(provisioning) {}
    
    void onConnect(BLEServer* pServer) override;
    void onDisconnect(BLEServer* pServer) override;
    
private:
    BLEProvisioning* pProvisioning;
};

// BLE Characteristic Callbacks
class BLEProvisioningCharacteristicCallbacks : public BLECharacteristicCallbacks {
public:
    BLEProvisioningCharacteristicCallbacks(BLEProvisioning* provisioning, const String& charType) 
        : pProvisioning(provisioning), characteristicType(charType) {}
    
    void onWrite(BLECharacteristic* pCharacteristic) override;
    void onRead(BLECharacteristic* pCharacteristic) override;
    
private:
    BLEProvisioning* pProvisioning;
    String characteristicType;
};

// Global instance
extern BLEProvisioning bleProvisioning;