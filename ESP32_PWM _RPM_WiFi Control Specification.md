# ESP32 PWM + RPM + WiFi Control Specification

---
## ⚠️ IMPORTANT AI AGENT INSTRUCTIONS ⚠️

**READ THIS SECTION FIRST before making any code changes to avoid common mistakes:**

### Critical Implementation Notes:
1. **Component Positioning**: Follow the exact layout specified in "Interactive Dashboard Features" section - positions are precisely defined and must not be altered
2. **Pole Pairs Location**: MUST be positioned **above** RPM display with horizontal layout (label left, combobox right)
3. **PWM Duty Edge Cases**: Implement special handling for 0% (constant LOW) and 100% (constant HIGH) duty cycles
4. **API Response Format**: Backend uses `{success: true/false}` format, frontend expects `data.success` (not `data.status`)
5. **Settings Management**: Save/Load functionality affects frequency, duty, max frequency, and pole pairs - test thoroughly via serial monitor
6. **Default Values**: Frequency defaults to 10kHz, duty defaults to 0%, pole pairs default to 2
7. **File Upload Sequence**: Always upload firmware first (`pio run --target upload`), then filesystem (`pio run --target uploadfs`)
8. **CSS Layout**: Use flexbox for horizontal layouts, avoid breaking existing positioning when adding new features
9. **JavaScript API Calls**: Include proper error handling and response validation for all API endpoints
10. **Serial Monitor**: Use `pio device monitor --baud 115200` to verify functionality after uploads

### Common Mistakes to Avoid:
- ❌ Don't break save/load functionality when modifying settings
- ❌ Don't use PWM hardware for 0% or 100% duty cycles
- ❌ Don't modify component positions without checking specification
- ❌ Don't forget to upload both firmware and filesystem after changes

---

## Project Title

**ESP32 Motor PWM Control and RPM Monitor with WiFi Interface**

## Goal

Develop firmware for an ESP32-PICO-KIT-V4.1 that:

1. Generates a PWM signal to control a motor driver (variable frequency and duty cycle).
2. Reads a tachometer input to calculate motor RPM based on selected pole pairs.
3. Provides a WiFi control interface (via web page or REST API) to set PWM parameters and read RPM values.

## Hardware Kit

ESP32-WROOM-32 (ESP32-PICO-KIT-V4.1 or compatible)

### Pin Assignments
- **PWM Output**: GPIO 12 (Motor driver control)
- **RPM Input**: GPIO 13 (Tachometer/encoder input)
- **Status LED**: GPIO 2 (Built-in LED)

### Hardware Connections
```
ESP32-WROOM-32
├── GPIO 12 → Motor Driver PWM Input
├── GPIO 13 → Tachometer Signal Input (Hall sensor/encoder)
├── GPIO 2  → Status LED (built-in)
├── 3.3V    → Sensor Power (if needed)
└── GND     → Common Ground
```

| Component  | Description                                                   | Implementation Notes                            |
| ---------- | ------------------------------------------------------------- | -------------------------------- |
| PWM Output | PWM signal to motor driver (GPIO 12)                                    | LEDC peripheral with adaptive resolution   |
| RPM Input  | Frequency input from motor tachometer (GPIO 13) | Hardware pulse counter (PCNT peripheral)                   |
| WiFi       | Built-in                                                      | 802.11 b/g/n (2.4 GHz only) |
| BLE        | Built-in Bluetooth Low Energy                                | WiFi credential provisioning            |
| Status LED | Built-in LED indicator (GPIO 2)                                            | System status indication           |


## Software Technical Specification

### Development Environment
- **Platform**: PlatformIO with Arduino Framework
- **Board**: ESP32-PICO-KIT-V4.1 (esp32doit-devkit-v1)
- **Language**: C++ (Arduino-style)

### Key Libraries
- **ArduinoJson**: REST API request/response handling
- **Preferences**: EEPROM-style persistent storage
- **SPIFFS**: Web interface file system
- **ESP32 BLE Arduino**: Bluetooth Low Energy provisioning
- **WiFi**: Network connectivity
- **WebServer**: HTTP server for dashboard

### Core Components
- **PWM Generation**: LEDC peripheral with adaptive resolution
- **PWM Duty Implementation**: 
  - Resolution: 10-bit (1024 steps) with frequency-adaptive scaling
- **RPM Measurement**: Hardware pulse counter (PCNT) with interrupt handling
- **BLE Provisioning**: Custom service for WiFi credential setup
- **Web Interface**: Single-page application with REST API backend
- **Settings Storage**: Non-volatile storage for frequency, duty, pole pairs, duty and frequency step.

### API Endpoints

The ESP32 web server provides the following RESTful API endpoints:

#### **GET /** - Web Dashboard
- **Purpose**: Serves the main web interface
- **Response**: HTML dashboard page
- **Content-Type**: `text/html`

#### **GET /api/status** - System Status
- **Purpose**: Get comprehensive system status including all motor parameters
- **Response Format**: JSON
- **Example Response**:
```json
{
  "frequency": 10000,
  "duty": 25.5,
  "polePairs": 2,
  "maxFrequency": 100000,
  "rpm": 1250.5,
  "uptime": "1:23:45",
  "wifiConnected": true,
  "wifiIP": "192.168.0.107",
  "bleConnected": false,
  "freeHeap": 245760,
  "title": "GMT Motor Control",
  "subtitle": "PWM Control & RPM Monitor",
  "bleDeviceName": "GMT_Motor_BLE"
}
```

#### **POST /api/pwm** - PWM Control
- **Purpose**: Set PWM frequency and/or duty cycle
- **Parameters**:
  - `frequency` (optional): PWM frequency in Hz (10-500000)
  - `duty` (optional): Duty cycle percentage (0-100)
- **Response Format**: `{success: true/false, message: "..."}`
- **Example**: `POST /api/pwm` with body `frequency=15000&duty=50.5`

#### **GET /api/rpm** - RPM Reading
- **Purpose**: Get current RPM measurement and related parameters
- **Response Format**: JSON
- **Example Response**:
```json
{
  "rpm": 1250.5,
  "polePairs": 2,
  "frequency": 10000,
  "duty": 25.5
}
```

#### **POST /api/pole-pairs** - Set Pole Pairs
- **Purpose**: Configure motor pole pairs for RPM calculation
- **Parameters**: `polePairs` (1-12)
- **Response Format**: `{success: true/false, message: "..."}`

#### **POST /api/pwm** - Update PWM Parameters
- **Purpose**: Set PWM frequency and/or duty cycle with immediate effect
- **Content-Type**: `application/json`
- **Body Parameters**:
  - `frequency`: PWM frequency in Hz (10-500000)
  - `duty`: Duty cycle percentage (0-100)
- **Response Format**: `{success: true/false, message: "..."}`
- **Special Cases**: 
  - 0% duty: GPIO set to constant LOW (no PWM hardware)
  - 100% duty: GPIO set to constant HIGH (no PWM hardware)

#### **GET /api/rpm** - Get RPM Data
- **Purpose**: Get current RPM measurement and related parameters
- **Response Format**: JSON with rpm, polePairs, frequency, duty
- **Update Rate**: Real-time hardware pulse counter (100ms intervals)

#### **POST /api/pole-pairs** - Set Motor Pole Pairs
- **Purpose**: Configure motor pole pairs for accurate RPM calculation
- **Content-Type**: `application/json`
- **Body Parameters**: `polePairs` (1-12)
- **Response Format**: `{success: true/false, message: "..."}`
- **Default Value**: 2 pole pairs

#### **POST /api/save** - Save Settings
- **Purpose**: Persist current configuration to EEPROM
- **Response Format**: `{success: true, message: "Settings saved to EEPROM"}`
- **Saved Parameters**: frequency, duty, max frequency, pole pairs, duty step size, frequency step size

#### **POST /api/load** - Load Settings
- **Purpose**: Restore configuration from EEPROM and apply to motor
- **Response Format**: JSON with success status and all loaded parameters
- **Loaded Parameters**: frequency, duty, max frequency, pole pairs, duty step size, frequency step size
- **Example Response**:
```json
{
  "success": true,
  "message": "Settings loaded from EEPROM",
  "frequency": 10000,
  "duty": 0,
  "polePairs": 2,
  "maxFrequency": 100000,
  "dutyStepSize": 1.0,
  "freqStepSize": 10
}
```

#### **GET /api/config** - Get Configuration
- **Purpose**: Retrieve current title, subtitle, BLE name, and step sizes
- **Response Format**: JSON
- **Example Response**:
```json
{
  "title": "GMT Motor Control",
  "subtitle": "PWM Control & RPM Monitor",
  "bleDeviceName": "GMT_Motor_BLE",
  "dutyStepSize": 1.0,
  "freqStepSize": 10,
  "language": "zh-CN"
}
```

#### **POST /api/config** - Update Configuration
- **Purpose**: Update display titles, BLE device name, step sizes, and language
- **Content-Type**: `application/json`
- **Body Parameters**:
  - `title`: Dashboard title (max 50 chars)
  - `subtitle`: Dashboard subtitle (max 50 chars)
  - `bleDeviceName`: BLE device name (max 30 chars)
  - `dutyStepSize`: Duty control step size (0.1-100.0)
  - `freqStepSize`: Frequency control step size (1-100000)
  - `language`: Interface language ("en" or "zh-CN")
- **Response Format**: `{success: true, message: "Configuration updated", ...}`

### Performance Targets
- **PWM Resolution**: 10-bit (1024 levels) with frequency-adaptive scaling
- **PWM Accuracy**: ±0.1% of set value with special handling for 0% and 100%
- **PWM Range**: 10 Hz to 500 kHz with real-time frequency adjustment
- **RPM Update Rate**: 10 Hz (100ms intervals) using hardware pulse counter
- **RPM Range**: 0-999,999 RPM (depends on motor pole pairs configuration)
- **Web Update Rate**: 1 Hz real-time polling with debounced API calls (300ms)
- **Memory Usage**: ~85KB program, ~58KB RAM, ~245KB free heap typical
- **BLE Range**: Standard Class 2 Bluetooth LE (approximately 10 meters)
- **WiFi Standards**: 802.11 b/g/n (2.4 GHz only)
- **API Response Time**: <100ms for most endpoints
- **Settings Persistence**: EEPROM storage with unlimited read/write cycles

## Functional Requirements

### PWM Output Control

* Adjustable frequency range: **10 Hz – 500 kHz**.
* Adjustable duty cycle: **0–100%**.
* Changes must apply immediately after new commands are received.
* Implemented adaptive duty resolution based on frequency
* Check if the 0 and 100% duty setting is correct

### RPM Measurement

* Use interrupt-based or hardware pulse counter for input.
* Pole pairs selectable via software (range: 1–12). The Pole pairs default value is 2.
* Measure input frequency in Hz.
* Calculate RPM using:
  ```
  RPM = (Frequency * 60) / PolePairs
  ```
* Update RPM reading every **100 ms**.

### BLE, WiFi Control

* BLE-based credential provisioning for initial setup
* Enable BLE and Disable WiFi/Web server at power up
* WiFi SSID and password received via BLE 
* Use the same Characteristic UUID for read status and write command
* Send both SSID and password in a single message, "ssid:password" format.
* BLE will feedback the SSID, password after send  SSID and password.
* After WIFI connected success, user can Read the current connected IP address
* Start the WEB server by sending command.
* **IMPORTANT**: Debug messages may show "Web Server: Running" but the server only starts after receiving "START_WEB" command via BLE

## Interactive Dashboard Features

The web interface shall provide a comprehensive motor control dashboard with the following components:

### Header Section

#### Title and Subtitle
* Positioned at the very top of the dashboard
* Large, customizable title (default: "GMT Motor Control")
* Subtitle below title (default: "PWM Control & RPM Monitor")
* Both title and subtitle can be customized via Configuration Panel
* Font size: Title 3em, Subtitle 1.5em

#### Connection Status Group
* Positioned directly below the title/subtitle block
* Horizontal layout with two status indicators side by side:
  * **WiFi Status**: Shows connection status with colored indicator (● green=connected, red=disconnected)
    - Displays IP address when connected (e.g., "WiFi ● 192.168.0.107")
    - Shows "Not Connected" when disconnected
  * **BLE Status**: Shows Bluetooth connection status with colored indicator
    - Displays BLE device name
* Label on left, status indicator and value on right
* Real-time updates via status polling

### Pole Pairs Section

* Positioned above RPM display
* Horizontal layout: label on left, dropdown selector on right
* Dropdown options: 1–12 pole pairs
* Default value: 2 pole pairs
* Immediately affects RPM calculation
* Value saved to EEPROM with Save Settings button

### RPM Display

* Positioned right below the Pole Pairs section
* Large, prominent circular display with gradient background
* Shows current RPM value with 1 decimal precision
* Font size: 4em for high visibility
* Real-time updates every 100ms via automatic polling
* Smooth value transitions to prevent flickering
* Color-coded background: gradient from cyan to blue

### PWM Duty Control Panel

* Positioned right below the RPM display
* Contained in a bordered panel with title "PWM Duty Control"
* Components arranged vertically:
  1. **Duty Cycle Input**: Numeric input field with label "Duty Cycle (%)"
     - Range: 0-100%
     - Step: 0.1% (adjustable)
     - Positioned on right of label
  2. **Slider Control**: Horizontal slider with +/- buttons
     - Range: 0-100%
     - Positioned between decrease (-) and increase (+) buttons
     - Real-time synchronization with numeric input
  3. **Step Size Control**: Dropdown positioned directly below slider
     - Label: "Step Size" (horizontal layout)
     - Options: 0.1%, 1%, 5%, 10%
     - Default: 1%
     - Controls increment/decrement buttons and slider step
     - Saved to EEPROM for persistence
  4. **Duty Presets**: Grid of 6 preset buttons (2 rows × 3 columns)
     - Values: 0%, 10%, 25%, 50%, 75%, 100%
     - One-click preset application
* Debounced updates (300ms) to prevent excessive API calls
* Default duty on power-up: 0%

### PWM Frequency Control Panel

* Positioned right below the Duty Control Panel
* Contained in a bordered panel with title "PWM Frequency Control"
* Components arranged vertically:
  1. **Max Frequency Limit**: Dropdown selector
     - Label: "Max Frequency Limit"
     - Options: 1 kHz, 10 kHz, 50 kHz, 100 kHz, 500 kHz
     - Default: 100 kHz
     - Limits the range of slider and numeric input
     - Positioned on right of label
  2. **Frequency Input**: Numeric input field with label "Frequency (Hz)"
     - Range: 10 Hz – 500 kHz
     - Dynamically limited by Max Frequency Limit
     - Positioned on right of label
  3. **Slider Control**: Horizontal slider with +/- buttons
     - Range: 10 Hz to selected max frequency
     - Positioned between decrease (-) and increase (+) buttons
     - Real-time synchronization with numeric input
  4. **Step Size Control**: Dropdown positioned directly below slider
     - Label: "Step Size" (horizontal layout)
     - Options: 1 Hz, 10 Hz, 100 Hz, 1000Hz
     - Default: 10 Hz
     - Controls increment/decrement buttons and slider step
     - Saved to EEPROM for persistence
* Debounced updates (300ms) to prevent excessive API calls
* Default frequency on power-up: 10,000 Hz (10 kHz) if EEPROM blank, or loaded from EEPROM

### Settings Management Buttons

* Positioned below the Frequency Control Panel
* Two buttons in horizontal layout:
  * **Save Settings**: Green button - Stores current configuration to EEPROM
    - Saves: frequency, duty, max frequency, pole pairs, step sizes, title, subtitle, BLE name
  * **Load Settings**: Blue button - Restores saved configuration from EEPROM
    - Loads all saved parameters and applies them to controls
* Toast notifications for success/error feedback

### System Status Panel

* Positioned below Settings buttons
* Displays real-time system information in a grid layout:
  * **PWM Frequency**: Current frequency in Hz
  * **PWM Duty**: Current duty cycle percentage
  * **Pole Pairs**: Active pole pairs setting
  * **System Uptime**: Formatted as HH:MM:SS
  * **Free Heap**: Available RAM in KB
* Updates automatically with status polling
* Color-coded panel with blue theme

### Configuration Panel

* Collapsible panel for advanced settings
* Positioned at bottom of dashboard
* Configuration options:
  * **Web Title**: Customizable dashboard title
  * **Web Subtitle**: Customizable dashboard subtitle  
  * **BLE Device Name**: Customizable Bluetooth device name (max 30 chars)
* Buttons:
  * **Apply Configuration**: Sends changes to ESP32 (requires reload)
  * **Load Configuration**: Retrieves current settings from ESP32
  * **Save to EEPROM**: Persists configuration to non-volatile storage

## Visual Feedback System

* **Toast Notifications**: Pop-up messages for user actions
  - Success notifications (green) for completed operations
  - Error notifications (red) for failed operations
  - Auto-dismiss after 3 seconds
* **Real-time Status Updates**: 
  - Connection status indicators with colored dots (● green/red)
  - Live IP address display when WiFi connected
  - BLE device name display when active
* **Input Validation**: 
  - Real-time validation with color-coded feedback
  - Range limits enforced on all numeric inputs
* **Smooth Animations**:
  - Value transitions to prevent flickering
  - Smooth state changes for all controls
* **Loading States**:
  - Debounced API calls (300ms) to prevent excessive requests
  - Visual feedback during updates

## API Endpoints Summary

### BLE Provisioning Protocol

The ESP32 uses a single BLE characteristic for both read and write operations:

**Service UUID**: `6e400001-b5a3-f393-e0a9-e50e24dcca9e`  
**Control Characteristic UUID**: `6e400002-b5a3-f393-e0a9-e50e24dcca9e`

#### **WiFi Credential Setup**
1. **Write** `"ssid:password"` to control characteristic
2. **Read** response: `"RECEIVED:ssid:****"` (credentials echoed with masked password)
3. **Status Updates** via notifications:
   - `"CONNECTING"` - WiFi connection in progress
   - `"WIFI_CONNECTED:192.168.0.107"` - WiFi connected with IP address (may be truncated)
   - `"READY_FOR_WEB:192.168.0.107"` - Ready for web server start command (may be truncated)

#### **Web Server Activation**
4. **Write** `"START_WEB"` to control characteristic
5. **Read** response: `"WEB_STARTED:192.168.0.107"` - Web server running

#### **IP Address Query** (NEW)
6. **Write** `"IP"` to control characteristic
7. **Read** response: `"192.168.0.111"` - Complete IP address without truncation
   - Available anytime after WiFi connection is established
   - Solves BLE notification truncation issues for long IP addresses

#### **Error Handling**
- Invalid format: `"ERROR:Use format 'ssid:password', 'START_WEB', or 'IP'"`
- Connection failed: `"FAILED:Connection timeout"`
- Premature web start: `"ERROR:Not ready for web server start"`
- IP request without WiFi: `"ERROR:WiFi not connected"`

#### **BLE Notification Setup**
**IMPORTANT**: To receive status notifications, notifications must be enabled on the control characteristic:
- In nRF Connect: Tap the notification icon (📱) next to the Control Characteristic
- Verify subscription with "Notifications enabled" confirmation
- Required for real-time WiFi connection progress updates

### HTTP API Response Format

All API endpoints return JSON responses with consistent format:
- **Success**: `{success: true, message: "...", ...}`
- **Error**: `{success: false, message: "Error description"}`

### CORS Support
All API endpoints include CORS headers for cross-origin access:
```
Access-Control-Allow-Origin: *
Content-Type: application/json
```

## Technical Implementation Details

### BLE Provisioning System
* **Single Characteristic Interface**: One characteristic handles read/write/notify operations
* **WiFi Credential Security**: Password masking in responses and serial output
* **Real-time Status Updates**: Notification-based progress reporting during WiFi connection
* **Manual Web Server Start**: Requires explicit "START_WEB" command for security
* **IP Address Resolution**: New "IP" command provides complete IP address without truncation
* **Notification Requirement**: Clients must enable notifications to receive status updates

### PWM Control Implementation
* **Hardware Peripheral**: ESP32 LEDC with frequency-adaptive resolution
* **Edge Case Handling**: Special GPIO control for 0% (LOW) and 100% (HIGH) duty cycles
* **Immediate Response**: Changes apply instantly without restart or delay
* **Resolution Scaling**: Automatic bit depth adjustment based on frequency requirements
* **Range Validation**: Input limits enforced at both frontend and backend levels

### RPM Measurement System
* **Hardware Counter**: ESP32 PCNT peripheral for accurate pulse counting
* **Configurable Pole Pairs**: 1-12 pole pairs with persistent storage
* **Real-time Updates**: 100ms refresh interval with smooth value transitions
* **Formula**: RPM = (Frequency × 60) / Pole Pairs
* **High Range Support**: 0-999,999 RPM measurement capability

### Settings Persistence
* **EEPROM Storage**: Non-volatile storage for all configuration parameters
* **Comprehensive Saving**: frequency, duty, max frequency, pole pairs, step sizes, language
* **Auto-restore**: Settings automatically loaded and applied on system startup
* **Step Size Control**: Duty and frequency step sizes stored and restored
* **Configuration API**: Complete settings management via REST API

### Web Interface Features
* **Single Page Application**: All controls on one responsive dashboard
* **Real-time Updates**: 1 Hz automatic polling for live data display
* **Debounced API Calls**: 300ms debouncing prevents excessive server requests
* **Input Validation**: Client-side validation with color-coded feedback
* **Toast Notifications**: Success/error feedback for all user actions
* **Multi-language Support**: English and Simplified Chinese interfaces

### Layout Improvements
* **Component Positioning**: Precise layout specifications for consistent UI
* **Step Size Controls**: Positioned directly below sliders for intuitive operation
* **Horizontal Label Layout**: Consistent design language throughout interface
* **Panel Organization**: Grouped controls within bordered sections for clarity
* **Responsive Design**: Maintains usability across different screen sizes
* **Preset Buttons**: Quick-access duty cycle presets (0%, 10%, 25%, 50%, 75%, 100%)

## Current Implementation Status

✅ **FULLY IMPLEMENTED** - All specification requirements have been completed:

### Core Features
- ✅ PWM generation with frequency-adaptive resolution (10 Hz - 500 kHz)
- ✅ RPM measurement using hardware pulse counter with configurable pole pairs (1-12)
- ✅ Real-time web dashboard with comprehensive motor controls
- ✅ Settings persistence and configuration management via EEPROM
- ✅ Complete REST API with consistent JSON response format

### BLE Provisioning System
- ✅ WiFi credential setup via single BLE characteristic
- ✅ Real-time status notifications during connection process
- ✅ Manual web server activation via BLE command
- ✅ IP address query command for complete address retrieval
- ✅ Comprehensive error handling and user feedback

### Advanced Features
- ✅ Multi-language support (English/Chinese) with persistent settings
- ✅ Customizable interface titles, subtitles, and BLE device names
- ✅ Configurable step sizes for duty cycle and frequency controls
- ✅ Responsive design for mobile and desktop access
- ✅ Real-time updates with debounced API calls

### Performance Optimizations
- ✅ Hardware-based pulse counting for accurate RPM measurement
- ✅ Frequency-adaptive PWM resolution for optimal control precision
- ✅ Special handling for 0% and 100% duty cycles (GPIO constant states)
- ✅ Memory-efficient operation with ~245KB free heap typical

### Quality Assurance
- ✅ Comprehensive error handling throughout system
- ✅ Input validation at both frontend and backend levels
- ✅ Serial console debugging and status reporting
- ✅ Robust BLE notification system with proper client subscription handling

## Installation and Deployment

### Build Requirements
```bash
# Build the project
pio run

# Upload firmware to ESP32
pio run --target upload

# Upload filesystem (web files) to ESP32
pio run --target uploadfs

# Monitor serial output for debugging
pio device monitor --baud 115200
```

### Deployment Sequence
1. **Firmware Upload**: Upload main application code first
2. **Filesystem Upload**: Upload web interface files to SPIFFS
3. **Serial Monitoring**: Verify successful initialization and BLE startup
4. **BLE Provisioning**: Connect via BLE app and provide WiFi credentials
5. **Web Access**: Access dashboard at provided IP address after web server start

## Troubleshooting and Support

### Common Issues and Solutions
- **BLE Notifications**: Ensure notifications are enabled on control characteristic
- **IP Address Truncation**: Use new "IP" command for complete address
- **WiFi Connection**: Verify credentials format "ssid:password"
- **Web Interface**: Confirm SPIFFS upload and web server activation
- **PWM Issues**: Check motor driver connections and signal levels
- **RPM Accuracy**: Verify pole pairs setting matches motor specifications

### Debug Information Sources
- **Serial Console**: Comprehensive logging at 115200 baud
- **BLE Notifications**: Real-time status updates during provisioning
- **Web API Responses**: Detailed success/error messages
- **System Status**: Live monitoring via /api/status endpoint
