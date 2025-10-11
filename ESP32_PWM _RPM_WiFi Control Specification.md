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

ESP32-PICO-KIT-V4.1
| Component  | Description                                                   | Notes                            |
| ---------- | ------------------------------------------------------------- | -------------------------------- |
| PWM Output | PWM signal to motor driver                                    | Controlled using LEDC or MCPWM   |
| RPM Input  | Frequency input from motor tachometer (Hall sensor / encoder) | Input-only pin                   |
| WiFi       | Built-in                                                      | Used for web or REST API control |
| Status LED | Optional indicator                                            | WiFi and update status           |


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

#### **POST /api/save** - Save Settings
- **Purpose**: Persist current configuration to EEPROM
- **Response Format**: `{success: true, message: "Settings saved to EEPROM"}`

#### **POST /api/load** - Load Settings
- **Purpose**: Restore configuration from EEPROM and apply to motor
- **Response Format**: JSON with success status and all loaded parameters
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
- **PWM Resolution**: 10-bit (adaptive based on frequency)
- **RPM Update Rate**: 100ms polling interval
- **Web Response Time**: <100ms for API calls
- **Memory Usage**: 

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
   - `"WIFI_CONNECTED:192.168.0.107"` - WiFi connected with IP address
   - `"READY_FOR_WEB:192.168.0.107"` - Ready for web server start command

#### **Web Server Activation**
4. **Write** `"START_WEB"` to control characteristic
5. **Read** response: `"WEB_STARTED:192.168.0.107"` - Web server running

#### **Error Handling**
- Invalid format: `"ERROR:Use format 'ssid:password' or 'START_WEB'"`
- Connection failed: `"FAILED:Connection timeout"`
- Premature web start: `"ERROR:Not ready for web server start"`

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

### Step Size Persistence
* Duty step size and frequency step size are now stored in EEPROM
* Values automatically applied when loading settings
* Step sizes control slider increments and +/- button adjustments
* Saved alongside other motor settings for complete state restoration

### Layout Improvements
* Step size controls positioned directly below sliders for better UX flow
* Horizontal label/value layout for consistent design language
* Grouped controls within bordered panels for visual organization
* Responsive design maintains usability across screen sizes
