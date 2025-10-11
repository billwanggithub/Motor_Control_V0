"""
Simple script to send START_WEB command to ESP32 via BLE
"""

import asyncio
from bleak import BleakClient, BleakScanner

# UUID from the serial output
SERVICE_UUID = "6e400001-b5a3-f393-e0a9-e50e24dcca9e"
CONTROL_CHAR_UUID = "6e400002-b5a3-f393-e0a9-e50e24dcca9e"  # Typical control characteristic

async def start_web_server():
    """Send START_WEB command to ESP32 via BLE"""
    
    print("Scanning for GMT_Motor_BLE...")
    
    # Scan for devices
    devices = await BleakScanner.discover(timeout=10.0)
    target_device = None
    
    for device in devices:
        if device.name and "GMT_Motor_BLE" in device.name:
            target_device = device
            print(f"Found device: {device.name} ({device.address})")
            break
    
    if not target_device:
        print("❌ GMT_Motor_BLE not found!")
        print("Available devices:")
        for device in devices:
            if device.name:
                print(f"  - {device.name}")
        return False
    
    # Connect and send command
    try:
        async with BleakClient(target_device) as client:
            print(f"✅ Connected to {target_device.name}")
            
            # Send START_WEB command
            await client.write_gatt_char(CONTROL_CHAR_UUID, "START_WEB".encode())
            print("🌐 START_WEB command sent")
            
            # Wait a bit
            await asyncio.sleep(3)
            print("✅ Command sent successfully")
            
    except Exception as e:
        print(f"❌ Error: {e}")
        return False
    
    return True

if __name__ == "__main__":
    asyncio.run(start_web_server())