"""
ESP32 Motor Control - WiFi Provisioning via BLE
This script sends WiFi credentials to the ESP32 via Bluetooth LE
"""

import asyncio
from bleak import BleakClient, BleakScanner

# UUIDs for the ESP32 Motor Control BLE service
SERVICE_UUID = "12345678-1234-1234-1234-123456789abc"
SSID_CHAR_UUID = "87654321-1234-1234-1234-123456789abc"
PASSWORD_CHAR_UUID = "11111111-2222-3333-4444-555555555555"
STATUS_CHAR_UUID = "22222222-3333-4444-5555-666666666666"

async def provision_wifi(ssid, password):
    """Send WiFi credentials to ESP32 via BLE"""
    
    print("Scanning for ESP32-Motor-Control...")
    
    # Scan for devices
    devices = await BleakScanner.discover(timeout=10.0)
    target_device = None
    
    for device in devices:
        if device.name == "ESP32-Motor-Control":
            target_device = device
            print(f"Found device: {device.name} ({device.address})")
            break
    
    if not target_device:
        print("❌ ESP32-Motor-Control not found!")
        print("Make sure ESP32 is powered on and BLE is active")
        return False
    
    # Connect and send credentials
    try:
        async with BleakClient(target_device) as client:
            print(f"✅ Connected to {target_device.name}")
            
            # Send SSID
            await client.write_gatt_char(SSID_CHAR_UUID, ssid.encode())
            print(f"📡 SSID sent: {ssid}")
            
            # Send Password
            await client.write_gatt_char(PASSWORD_CHAR_UUID, password.encode())
            print("🔐 Password sent")
            
            # Wait for connection attempt
            print("⏳ Waiting for WiFi connection...")
            await asyncio.sleep(10)
            
            # Check status
            status_bytes = await client.read_gatt_char(STATUS_CHAR_UUID)
            status = status_bytes.decode()
            print(f"📊 Status: {status}")
            
            if status.startswith("SUCCESS:"):
                ip_address = status.split(":")[1]
                print(f"🎉 WiFi connected successfully!")
                print(f"🌐 IP Address: {ip_address}")
                print(f"🖥️  Web Dashboard: http://{ip_address}")
                return True
            else:
                print(f"❌ WiFi connection failed: {status}")
                return False
                
    except Exception as e:
        print(f"❌ Error: {e}")
        return False

async def main():
    """Main function"""
    print("=== ESP32 Motor Control WiFi Provisioning ===\n")
    
    # Get WiFi credentials from user
    ssid = input("Enter WiFi SSID: ").strip()
    password = input("Enter WiFi Password: ").strip()
    
    if not ssid:
        print("❌ SSID cannot be empty")
        return
    
    print(f"\n📡 Connecting to WiFi: {ssid}")
    success = await provision_wifi(ssid, password)
    
    if success:
        print("\n✅ Provisioning completed successfully!")
        print("You can now access the web dashboard.")
    else:
        print("\n❌ Provisioning failed. Please try again.")

if __name__ == "__main__":
    # Install required package: pip install bleak
    try:
        asyncio.run(main())
    except KeyboardInterrupt:
        print("\n⏹️  Provisioning cancelled by user")
    except ImportError:
        print("❌ Please install required package: pip install bleak")