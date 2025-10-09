/*
 * ESP32 BLE Client for WiFi Provisioning
 * This Arduino sketch can be used with another ESP32 to provision WiFi credentials
 */

#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEClient.h>

// Service and characteristic UUIDs
static BLEUUID serviceUUID("12345678-1234-1234-1234-123456789abc");
static BLEUUID ssidCharUUID("87654321-1234-1234-1234-123456789abc");
static BLEUUID passwordCharUUID("11111111-2222-3333-4444-555555555555");
static BLEUUID statusCharUUID("22222222-3333-4444-5555-666666666666");

BLEClient* pClient;
BLERemoteService* pRemoteService;

// WiFi credentials to send
const char* WIFI_SSID = "YourWiFiName";        // ⚠️ Change this to your WiFi SSID
const char* WIFI_PASSWORD = "YourWiFiPassword"; // ⚠️ Change this to your WiFi password

class MyClientCallback : public BLEClientCallbacks {
  void onConnect(BLEClient* pclient) {
    Serial.println("✅ Connected to ESP32-Motor-Control");
  }

  void onDisconnect(BLEClient* pclient) {
    Serial.println("❌ Disconnected from ESP32-Motor-Control");
  }
};

void setup() {
  Serial.begin(115200);
  Serial.println("=== ESP32 Motor Control WiFi Provisioning ===");
  
  BLEDevice::init("ESP32-Provisioner");
  
  // Scan for the target device
  Serial.println("🔍 Scanning for ESP32-Motor-Control...");
  
  BLEScan* pBLEScan = BLEDevice::getScan();
  BLEScanResults foundDevices = pBLEScan->start(10);
  
  BLEAdvertisedDevice* targetDevice = nullptr;
  
  for (int i = 0; i < foundDevices.getCount(); i++) {
    BLEAdvertisedDevice device = foundDevices.getDevice(i);
    
    if (device.getName() == "ESP32-Motor-Control") {
      Serial.printf("📡 Found target device: %s\n", device.getName().c_str());
      targetDevice = &device;
      break;
    }
  }
  
  if (targetDevice == nullptr) {
    Serial.println("❌ ESP32-Motor-Control not found!");
    Serial.println("Make sure the target ESP32 is powered on and advertising");
    return;
  }
  
  // Connect to the device
  pClient = BLEDevice::createClient();
  pClient->setClientCallbacks(new MyClientCallback());
  
  if (pClient->connect(targetDevice)) {
    Serial.println("🔗 Connection established");
    
    // Get the service
    pRemoteService = pClient->getService(serviceUUID);
    
    if (pRemoteService != nullptr) {
      Serial.println("🔍 Service found");
      
      // Send WiFi credentials
      if (sendWiFiCredentials()) {
        Serial.println("📡 Credentials sent successfully");
        
        // Check connection status
        delay(10000); // Wait for connection attempt
        checkConnectionStatus();
      } else {
        Serial.println("❌ Failed to send credentials");
      }
    } else {
      Serial.println("❌ Service not found");
    }
  } else {
    Serial.println("❌ Failed to connect");
  }
}

bool sendWiFiCredentials() {
  // Send SSID
  BLERemoteCharacteristic* pSSIDChar = pRemoteService->getCharacteristic(ssidCharUUID);
  if (pSSIDChar != nullptr) {
    pSSIDChar->writeValue(WIFI_SSID, strlen(WIFI_SSID));
    Serial.printf("📡 SSID sent: %s\n", WIFI_SSID);
  } else {
    Serial.println("❌ SSID characteristic not found");
    return false;
  }
  
  delay(1000);
  
  // Send Password
  BLERemoteCharacteristic* pPasswordChar = pRemoteService->getCharacteristic(passwordCharUUID);
  if (pPasswordChar != nullptr) {
    pPasswordChar->writeValue(WIFI_PASSWORD, strlen(WIFI_PASSWORD));
    Serial.println("🔐 Password sent");
  } else {
    Serial.println("❌ Password characteristic not found");
    return false;
  }
  
  return true;
}

void checkConnectionStatus() {
  BLERemoteCharacteristic* pStatusChar = pRemoteService->getCharacteristic(statusCharUUID);
  if (pStatusChar != nullptr) {
    std::string status = pStatusChar->readValue();
    Serial.printf("📊 Connection Status: %s\n", status.c_str());
    
    if (status.find("SUCCESS:") == 0) {
      String ipAddress = status.substr(8).c_str();
      Serial.println("🎉 WiFi connection successful!");
      Serial.printf("🌐 IP Address: %s\n", ipAddress.c_str());
      Serial.printf("🖥️  Web Dashboard: http://%s\n", ipAddress.c_str());
    } else {
      Serial.printf("❌ WiFi connection failed: %s\n", status.c_str());
    }
  } else {
    Serial.println("❌ Status characteristic not found");
  }
}

void loop() {
  delay(1000);
}