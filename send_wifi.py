import serial
import time

# Connect to ESP32
ser = serial.Serial('COM10', 115200, timeout=1)
time.sleep(2)  # Wait for connection

# Send WiFi credentials
wifi_command = "wifi:wang_home_2.4g:80611881\n"
print(f"Sending: {wifi_command.strip()}")
ser.write(wifi_command.encode())

# Read response
time.sleep(1)
while ser.in_waiting:
    response = ser.readline().decode().strip()
    if response:
        print(f"Response: {response}")

ser.close()
print("Done!")