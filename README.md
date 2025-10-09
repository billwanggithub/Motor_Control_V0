# ESP32 Motor PWM Control and RPM Monitor with WiFi Interface

## Project Overview

This project implements a comprehensive motor control system for ESP32-WROOM-32 that provides:

- **PWM Motor Control**: Variable frequency (10 Hz - 500 kHz) and duty cycle (0-100%)
- **RPM Monitoring**: Real-time tachometer input processing with configurable pole pairs
- **BLE WiFi Provisioning**: Secure credential setup via Bluetooth Low Energy
- **Web Dashboard**: Interactive HTML5 control interface with real-time updates
- **Settings Persistence**: EEPROM storage for configuration parameters

## Hardware Configuration

### Pin Assignments
- **PWM Output**: GPIO 12 (Motor driver control)
- **RPM Input**: GPIO 13 (Tachometer/encoder input)
- **Status LED**: GPIO 2 (Built-in LED)

### Connections
```
ESP32-WROOM-32
├── GPIO 12 → Motor Driver PWM Input
├── GPIO 13 → Tachometer Signal Input (Hall sensor/encoder)
├── GPIO 2  → Status LED (built-in)
├── 3.3V    → Sensor Power (if needed)
└── GND     → Common Ground
```

## Software Features

### 1. Motor Control System
- **PWM Generation**: Uses ESP32 LEDC peripheral for precise control
- **Frequency Range**: 10 Hz to 500 kHz with real-time adjustment
- **Duty Cycle**: 0-100% with 0.1% precision
- **Immediate Response**: Changes apply instantly upon command

### 2. RPM Measurement
- **Pulse Counter**: Hardware-based counting using ESP32 PCNT peripheral
- **Pole Pairs**: Configurable 1-12 pole pairs for accurate RPM calculation
- **Update Rate**: 100ms refresh interval for smooth readings
- **Formula**: RPM = (Frequency × 60) / Pole Pairs

### 3. BLE WiFi Provisioning
- **Device Name**: "ESP32-Motor-Control"
- **Credential Setup**: SSID and password via BLE characteristics
- **Status Feedback**: Connection success/failure notification
- **Automatic Transition**: BLE → WiFi → Web Server activation

### 4. Web Dashboard Features

#### Real-time RPM Display
- Large, prominent display with 1 decimal precision
- Color-coded visual emphasis
- Smooth value transitions with shimmer effects

#### PWM Frequency Control
- Dropdown selector for max frequency limits (1kHz, 10kHz, 50kHz, 100kHz, 500kHz)
- Real-time slider control (0-500kHz range)
- Numeric input field for precise entry
- Up/Down buttons with configurable step sizes (1, 10, 100 Hz)
- Synchronized slider and input field updates

#### PWM Duty Control
- Real-time slider control (0-100%)
- Numeric input field for precise entry
- Up/Down buttons with configurable step sizes (0.1%, 1%, 5%, 10%)
- Preset buttons: 0%, 10%, 25%, 50%, 75%, 100%
- Arranged in 2×3 grid layout

#### Settings Management
- **Save**: Stores frequency, duty, max frequency, pole pairs to EEPROM
- **Load**: Restores saved settings from EEPROM
- **Default Values**: 10kHz frequency, 0% duty on power-up

#### System Status Panel
- Current PWM frequency and duty cycle
- Active pole pairs and max frequency configuration
- System uptime (HH:MM:SS format)
- WiFi connection status with pulse animation
- Free memory display
- Real-time communication status

### 5. Visual Feedback System
- Input validation with color-coded borders
- Loading indicators during API calls
- Success/error toast notifications
- Smooth animations for value changes
- Responsive design for mobile devices

## API Endpoints

### GET /api/status
Returns complete system status including RPM, settings, uptime, and connection info.

### POST /api/pwm
Updates PWM parameters:
- `frequency` (10-500000 Hz)
- `duty` (0-100%)
- `polePairs` (1-12)
- `maxFrequency` (1000-500000 Hz)

### GET /api/rpm
Returns current RPM and motor parameters.

### POST /api/save
Saves current settings to EEPROM.

### POST /api/load
Loads settings from EEPROM and applies them.

## Installation and Setup

### 1. Hardware Setup
1. Connect motor driver to GPIO 12
2. Connect tachometer signal to GPIO 13
3. Ensure common ground connections
4. Power ESP32 via USB or external supply

### 2. Software Installation
1. Install PlatformIO in VS Code
2. Clone/download this project
3. Open project in PlatformIO
4. Build and upload to ESP32

```bash
# Build the project
pio run

# Upload to ESP32
pio run --target upload

# Upload filesystem (web files)
pio run --target uploadfs

# Monitor serial output
pio device monitor
```

### 3. Initial Configuration
1. Power on ESP32
2. Connect to "ESP32-Motor-Control" BLE device
3. Send WiFi SSID and password via BLE characteristics
4. Wait for connection confirmation
5. Access web interface at displayed IP address

## BLE Characteristics

| Service UUID | Characteristic UUID | Purpose |
|--------------|-------------------|---------|
| 12345678-1234-1234-1234-123456789abc | 87654321-1234-1234-1234-123456789abc | WiFi SSID (Write) |
| 12345678-1234-1234-1234-123456789abc | 11111111-2222-3333-4444-555555555555 | WiFi Password (Write) |
| 12345678-1234-1234-1234-123456789abc | 22222222-3333-4444-5555-666666666666 | Connection Status (Read/Notify) |

## Configuration Parameters

### Default Settings
- **Frequency**: 10,000 Hz
- **Duty Cycle**: 0%
- **Pole Pairs**: 1
- **Max Frequency**: 100,000 Hz
- **Title**: "ESP32 Motor Control"
- **Subtitle**: "PWM & RPM Monitor"

### Adjustable Ranges
- **PWM Frequency**: 10 Hz - 500 kHz
- **Duty Cycle**: 0 - 100% (0.1% resolution)
- **Pole Pairs**: 1 - 12
- **Step Sizes**: Configurable for both frequency and duty

## Troubleshooting

### Common Issues

1. **BLE Not Visible**
   - Ensure ESP32 is powered and programmed correctly
   - Check serial monitor for BLE initialization messages
   - Try restarting ESP32

2. **WiFi Connection Failed**
   - Verify SSID and password are correct
   - Check WiFi signal strength
   - Ensure WiFi network supports ESP32 (2.4GHz)

3. **Web Interface Not Loading**
   - Confirm SPIFFS upload completed successfully
   - Check IP address in serial monitor
   - Verify ESP32 and client are on same network

4. **Inaccurate RPM Readings**
   - Verify tachometer signal connections
   - Check pole pairs setting matches motor
   - Ensure signal levels are 3.3V compatible

5. **PWM Not Working**
   - Check motor driver connections to GPIO 12
   - Verify driver accepts 3.3V logic levels
   - Monitor serial output for error messages

### Serial Monitor Commands
The system provides detailed logging via serial interface:
- System initialization status
- BLE connection events
- WiFi connection progress
- PWM setting changes
- RPM calculation updates

## Performance Specifications

- **PWM Resolution**: 10-bit (1024 levels)
- **PWM Accuracy**: ±0.1% of set value
- **RPM Update Rate**: 10 Hz (100ms intervals)
- **RPM Range**: 0-999,999 RPM (depends on pole pairs)
- **Web Update Rate**: 1 Hz real-time polling
- **Memory Usage**: ~80KB program, ~20KB RAM

## Safety Considerations

1. **Motor Ratings**: Ensure motor driver can handle desired PWM frequency
2. **Power Supply**: Verify adequate current capacity for motor and ESP32
3. **Signal Levels**: Confirm tachometer outputs 3.3V compatible signals
4. **Grounding**: Maintain proper ground connections between all components
5. **Heat Dissipation**: Monitor motor driver temperature at high duty cycles

## License

This project is provided as-is for educational and development purposes. Modify and use according to your specific requirements.

## Support

For technical support or feature requests, please refer to the project documentation or contact the development team.