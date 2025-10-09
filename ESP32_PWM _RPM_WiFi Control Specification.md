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

Develop firmware for an ESP32-WROOM-32 that:

1. Generates a PWM signal to control a motor driver (variable frequency and duty cycle).
2. Reads a tachometer input to calculate motor RPM based on selected pole pairs.
3. Provides a WiFi control interface (via web page or REST API) to set PWM parameters and read RPM values.

## Hardware Kit

ESP32-WROOM-32
| Component  | Description                                                   | Notes                            |
| ---------- | ------------------------------------------------------------- | -------------------------------- |
| PWM Output | PWM signal to motor driver                                    | Controlled using LEDC or MCPWM   |
| RPM Input  | Frequency input from motor tachometer (Hall sensor / encoder) | Input-only pin                   |
| WiFi       | Built-in                                                      | Used for web or REST API control |
| Status LED | Optional indicator                                            | WiFi and update status           |

### Pin Assignments
- **PWM Output**: GPIO 12 (Motor driver control)
- **RPM Input**: GPIO 13 (Tachometer/encoder input)
- **Status LED**: GPIO 2 (Built-in LED)

## Software Technical Specification

### Development Environment
- **Platform**: PlatformIO with Arduino Framework
- **Board**: ESP32-WROOM-32 (esp32doit-devkit-v1)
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
  - 0% duty: GPIO set to constant LOW
  - 100% duty: GPIO set to constant HIGH (true 100% output)
  - 1-99% duty: LEDC hardware PWM with calculated duty value
  - Resolution: 10-bit (1024 steps) with frequency-adaptive scaling
- **RPM Measurement**: Hardware pulse counter (PCNT) with interrupt handling
- **BLE Provisioning**: Custom service for WiFi credential setup
- **Web Interface**: Single-page application with REST API backend
- **Settings Storage**: Non-volatile storage for frequency, duty, pole pairs

### API Endpoints
- `/api/pwm` - PWM frequency/duty control
- `/api/rpm` - Real-time RPM readings
- `/api/pole-pairs` - Pole pairs configuration
- `/api/settings/save` - Store settings to EEPROM
- `/api/settings/load` - Restore settings from EEPROM

### Performance Targets
- **PWM Resolution**: 10-bit (adaptive based on frequency)
- **RPM Update Rate**: 100ms polling interval
- **Web Response Time**: <100ms for API calls
- **Memory Usage**: <512KB flash, <32KB RAM

## Functional Requirements

### PWM Output Control

* Adjustable frequency range: **10 Hz – 500 kHz**.
* Adjustable duty cycle: **0–100%**.
* Changes must apply immediately after new commands are received.
* Implemented adaptive duty resolution based on frequency
* Check the 100% duty setting is real 100% duty output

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
* send both SSID and password in a single message, "ssid:password" format.
* BLE will feedback the SSID, password success
* After BLE feedback, connect to WIFI and start the WEB server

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
* Default value: 1 pole pair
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

* `/api/status` - GET: System status with all current values
* `/api/pwm` - POST: Set PWM frequency and/or duty cycle
* `/api/rpm` - GET: Current RPM reading
* `/api/pole-pairs` - POST: Set pole pairs configuration
* `/api/save` - POST: Save all settings to EEPROM
* `/api/load` - POST: Load all settings from EEPROM
* `/api/config` - GET: Get configuration (title, subtitle, BLE name, step sizes)
* `/api/config` - POST: Update configuration (title, subtitle, BLE name, step sizes)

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
