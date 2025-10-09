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

### Title and subtitle

* Title and subtitle on the top most
* WiFi connection status indicator on the right of Title and subtitle block

### RPM Display

* Positioned right below the Title and subtitle block .
* Large, prominent RPM value display with 1 decimal precision
* Real-time updates via automatic polling
* Visual emphasis with color-coded display
* Smooth value transitions to prevent flickering

### Pole Pairs

* a combobox is to select the pole pairs. The items are 1~12
* positioned above RPM display. The combobox is positioned of right of the pole pairs label.

### PWM Frequency Control

* Dropdown selector for maximum frequency limits (1kHz, 10kHz, 50kHz, 100kHz, 500kHz) for slider and Numeric input range limit. 
Positioned on right of the Max Frequency Limit label.
* Slider control for real-time frequency adjustment(0~ 500KHz).
* Numeric input field for precise frequency entry . Positioned just on right of frequency label.
* Up, Down Button for frequency aadjustment. 
* a frequency step size comobox drop down list for frequency step selection. The steps are 1,10,100.  Positioned on right of the label.
* the step size group must positioned on right of frequency Numeric input .
* The step size of Up, Down Button and slider is controlled by the step size comobox
* Real-time synchronization between slider and input field
* Debounced to prevent excessive API calls
* When power up, the default freqiency 1s 10000KHz if eeprom is blank or read from eeprom if saved.

### PWM Duty Control

* Slider control for real-time duty adjustment (1-100).
* Numeric input field for precise duty entry . Positioned just on right of duty cycle label.
* Up, Down Button for duty aadjustment. 
* a step size comobox drop down list for duty step selection. The steps are 0.1,1,5,10. Positioned on right of the label.
* the duty step size group must positioned on right of duty Numeric input .
* a group of duty preset buttons arranged by 2 rows and 3 columns. The Setting are 0, 10, 25, 50, 75, 100.
* The step size of Up, Down Button and slider is controlled by the step size comobox
* Real-time synchronization between slider and input field
* Debounced to prevent excessive API calls
* When power up, the default duty is 0 Don't save duty to eeprom.

## PWM control group

* The position of duty controls must positioned right below the RPM display
* The position of frequency controls must positioned right below duty controls
* The Duty controls and frequency controls are group together and seperated by box

#### Settings Management
- **Save**: Stores frequency, duty, max frequency, pole pairs to EEPROM
- **Load**: Restores saved settings from EEPROM
- **Default Values**: 10kHz frequency, 0% duty on power-up

#### Customized string

- BLE broadcast name
- Web server title and subtitle

## System Status Panel
* Current PWM frequency and duty cycle display
* Active pole pairs and max frequency configuration
* System uptime counter with formatted display (HH:MM:SS)
* WiFi connection status indicator 
* Real-time connection status with pulse animations
* Live update indicator showing communication status

## Visual Feedback System
* Real-time input validation with color-coded borders
* Pending/updating/success states for all controls
* Smooth animations for value changes
* Error messaging for invalid configurations
* Loading indicators during API calls
* Success/error toast notifications
