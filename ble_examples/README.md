# BLE WiFi Provisioning Test

This directory contains example code and tools for testing the BLE WiFi provisioning feature.

## Using a Mobile App

You can use generic BLE scanner apps like:
- **nRF Connect** (Nordic) - Available for iOS and Android
- **BLE Scanner** - Android
- **LightBlue** - iOS

### Connection Steps:

1. **Scan for Devices**: Look for "ESP32-Motor-Control"
2. **Connect**: Tap to connect to the device
3. **Find Service**: Look for service UUID: `6e400001-b5a3-f393-e0a9-e50e24dcca9e` (Nordic UART Service)
4. **Write SSID**: 
   - Find RX characteristic: `6e400002-b5a3-f393-e0a9-e50e24dcca9e` (WRITE property)
   - Write: `SSID:your_network_name` (include the "SSID:" prefix)
5. **Write Password**: 
   - Use same RX characteristic: `6e400002-b5a3-f393-e0a9-e50e24dcca9e`
   - Write: `PASS:your_wifi_password` (include the "PASS:" prefix)
6. **Check Status**: 
   - Read TX characteristic: `6e400003-b5a3-f393-e0a9-e50e24dcca9e` (READ, NOTIFY)
   - Or read Status characteristic: `6e400004-b5a3-f393-e0a9-e50e24dcca9e`
   - Should show "SUCCESS:IP_ADDRESS" when WiFi connects

## Arduino/ESP32 BLE Client Example

```cpp
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEClient.h>

// Service and characteristic UUIDs
static BLEUUID serviceUUID("6e400001-b5a3-f393-e0a9-e50e24dcca9e");
static BLEUUID ssidCharUUID("6e400002-b5a3-f393-e0a9-e50e24dcca9e");
static BLEUUID passwordCharUUID("6e400003-b5a3-f393-e0a9-e50e24dcca9e");
static BLEUUID statusCharUUID("6e400004-b5a3-f393-e0a9-e50e24dcca9e");

BLEClient* pClient;
BLERemoteService* pRemoteService;

void setup() {
    Serial.begin(115200);
    
    BLEDevice::init("ESP32-Client");
    
    // Scan for the server
    BLEScan* pBLEScan = BLEDevice::getScan();
    BLEScanResults foundDevices = pBLEScan->start(5);
    
    for (int i = 0; i < foundDevices.getCount(); i++) {
        BLEAdvertisedDevice device = foundDevices.getDevice(i);
        
        if (device.getName() == "ESP32-Motor-Control") {
            // Found our device
            pClient = BLEDevice::createClient();
            
            if (pClient->connect(&device)) {
                Serial.println("Connected to ESP32-Motor-Control");
                
                // Get the service
                pRemoteService = pClient->getService(serviceUUID);
                
                if (pRemoteService != nullptr) {
                    // Send WiFi credentials
                    sendWiFiCredentials("YourWiFiSSID", "YourWiFiPassword");
                    
                    // Check status
                    delay(5000);
                    checkConnectionStatus();
                }
            }
            break;
        }
    }
}

void sendWiFiCredentials(String ssid, String password) {
    // Write SSID
    BLERemoteCharacteristic* pSSIDChar = pRemoteService->getCharacteristic(ssidCharUUID);
    if (pSSIDChar != nullptr) {
        pSSIDChar->writeValue(ssid.c_str(), ssid.length());
        Serial.println("SSID sent: " + ssid);
    }
    
    // Write Password
    BLERemoteCharacteristic* pPasswordChar = pRemoteService->getCharacteristic(passwordCharUUID);
    if (pPasswordChar != nullptr) {
        pPasswordChar->writeValue(password.c_str(), password.length());
        Serial.println("Password sent");
    }
}

void checkConnectionStatus() {
    BLERemoteCharacteristic* pStatusChar = pRemoteService->getCharacteristic(statusCharUUID);
    if (pStatusChar != nullptr) {
        String status = pStatusChar->readValue().c_str();
        Serial.println("Connection Status: " + status);
    }
}

void loop() {
    delay(1000);
}
```

## Python BLE Client Example

```python
import asyncio
from bleak import BleakClient, BleakScanner

# UUIDs
SERVICE_UUID = "6e400001-b5a3-f393-e0a9-e50e24dcca9e"
SSID_CHAR_UUID = "6e400002-b5a3-f393-e0a9-e50e24dcca9e"
PASSWORD_CHAR_UUID = "6e400003-b5a3-f393-e0a9-e50e24dcca9e"
STATUS_CHAR_UUID = "6e400004-b5a3-f393-e0a9-e50e24dcca9e"

async def provision_wifi(ssid, password):
    # Scan for device
    devices = await BleakScanner.discover()
    target_device = None
    
    for device in devices:
        if device.name == "ESP32-Motor-Control":
            target_device = device
            break
    
    if not target_device:
        print("ESP32-Motor-Control not found")
        return
    
    # Connect and send credentials
    async with BleakClient(target_device) as client:
        print(f"Connected to {target_device.name}")
        
        # Send SSID
        await client.write_gatt_char(SSID_CHAR_UUID, ssid.encode())
        print(f"SSID sent: {ssid}")
        
        # Send Password
        await client.write_gatt_char(PASSWORD_CHAR_UUID, password.encode())
        print("Password sent")
        
        # Wait and check status
        await asyncio.sleep(10)
        status = await client.read_gatt_char(STATUS_CHAR_UUID)
        print(f"Status: {status.decode()}")

# Usage
asyncio.run(provision_wifi("YourWiFiSSID", "YourWiFiPassword"))
```

## Troubleshooting

1. **Device Not Found**: Ensure ESP32 is powered and BLE is active
2. **Connection Failed**: Try restarting ESP32 and scanning again  
3. **Characteristics Not Found**: Verify UUIDs match exactly
4. **WiFi Connection Failed**: Check SSID/password and signal strength

## Status Responses

- **SUCCESS:192.168.1.100** - WiFi connected successfully, IP address provided
- **FAILED:Connection timeout** - WiFi connection failed
- **FAILED:Invalid credentials** - Wrong SSID or password