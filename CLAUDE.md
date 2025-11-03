# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

This is an ESP32-S3-based motor control system with PWM generation, RPM monitoring, BLE WiFi provisioning, and a web-based dashboard. The firmware runs on **ESP32-S3-DevKitC-1-N16R8** (16MB Flash + 8MB PSRAM) and provides:
- PWM control (10 Hz - 500 kHz) with adaptive resolution using LEDC peripheral
- RPM measurement via **MCPWM capture peripheral** (80 MHz hardware timer, 12.5ns resolution) with configurable pole pairs
- BLE provisioning for WiFi credentials
- Web dashboard for real-time motor control and monitoring
- EEPROM persistence for settings
- **USB-CDC support** for direct USB serial communication (no UART chip required)
- **RGB LED status indicator** (WS2812 on GPIO 48)

## Build Commands

### Building and Uploading
```bash
# Build the project
pio run

# Upload firmware to ESP32 (must be done FIRST)
pio run --target upload

# Upload filesystem (web interface files) to SPIFFS (must be done AFTER firmware)
pio run --target uploadfs

# Monitor serial output (essential for debugging)
pio device monitor --baud 115200

# Full deployment sequence (run in order)
pio run --target upload && pio run --target uploadfs && pio device monitor --baud 115200
```

**CRITICAL**: Always upload firmware before filesystem. The filesystem contains web interface files in the `data/` directory.

### Serial Port Configuration
The upload port is configured in `platformio.ini` as `upload_port = COM22`. Update this if using a different port.

## Architecture Overview

### System States and Flow

The system operates through distinct states managed in `main.cpp`:

1. **SYSTEM_BLE_PROVISIONING**: Initial state at power-up
   - BLE advertising active, WiFi disabled
   - Waiting for WiFi credentials via BLE
   - **RGB LED**: slow blink blue (1 Hz)

2. **SYSTEM_WIFI_CONNECTING**: After receiving credentials
   - Attempting WiFi connection (30 second timeout)
   - **RGB LED**: fast blink yellow (5 Hz)

3. **SYSTEM_WIFI_CONNECTED**: WiFi connected, web server NOT started
   - Waiting for manual "START_WEB" command via BLE
   - BLE remains active for commands
   - IP address available but web server inactive

4. **SYSTEM_RUNNING**: Fully operational
   - Web server active and serving dashboard
   - BLE remains active alongside WiFi
   - RPM monitoring active
   - **RGB LED**: solid green (connected) or blinking red (disconnected)

### Key Architectural Components

#### 1. BLE Provisioning System (`ble_provisioning.cpp/h`)
- **Single Characteristic Interface**: Uses one BLE characteristic for both read and write operations
- **Service UUID**: `6e400001-b5a3-f393-e0a9-e50e24dcca9e`
- **Control Characteristic**: `6e400002-b5a3-f393-e0a9-e50e24dcca9e`
- **Commands**:
  - `"ssid:password"` - Provide WiFi credentials
  - `"START_WEB"` - Manually start web server
  - `"IP"` - Query IP address (solves BLE notification truncation)
  - `"VER"` - Query firmware version (returns `VERSION:x.x.x`)
- **State Machine**: Manages provisioning flow with callbacks to main application
- **Persistent Operation**: BLE remains active after WiFi connection for future commands

#### 2. PWM Generation (`main.cpp` - `setPWMFrequency()` and `setPWMDuty()`)
- **Hardware**: ESP32-S3 LEDC peripheral on **GPIO 10**
- **Adaptive Resolution**:
  - 10-bit (1024 levels) for frequencies ≤ 40 kHz
  - 9-bit (512 levels) for 40-80 kHz
  - 8-bit (256 levels) for > 80 kHz
- **Edge Case Handling**:
  - 0% duty: LEDC stopped, GPIO set to constant LOW
  - 100% duty: LEDC stopped, GPIO set to constant HIGH
  - This ensures true 0% and 100% duty cycles
- **Frequency-adaptive fallback**: Automatically reduces resolution if timer config fails

#### 3. RPM Measurement (`main.cpp` - `setupRPMCounter()` and `updateRPM()`)
- **Hardware**: ESP32-S3 **MCPWM capture peripheral** (CAP0) on **GPIO 11**
- **Capture Timer**: 80 MHz APB clock hardware timer (12.5ns resolution) for precise edge timing
- **Callback-driven**: ISR `mcpwm_capture_callback()` processes rising edge captures
- **Calculation**: `RPM = (Frequency × 60) / Pole Pairs`
- **Frequency Measurement**: `Frequency = TIMER_FREQ / capture_period_ticks`
- **Timeout**: Sets RPM to 0 if no signal for >1 second
- **Configurable Pole Pairs**: 1-12 pole pairs, default 2
- **ESP-IDF MCPWM API**: Uses ESP-IDF MCPWM driver directly for maximum precision and hardware offloading

#### 4. Settings Persistence (`main.cpp` - `saveSettings()` and `loadSettings()`)
- **Storage**: ESP32 Preferences API (EEPROM-style)
- **Namespace**: "motor_ctrl"
- **Saved Parameters**:
  - PWM frequency and duty cycle
  - Pole pairs and max frequency
  - Step sizes for duty and frequency controls
  - UI customization (title, subtitle, BLE device name)
  - Language preference
- **Auto-load**: Settings automatically restored on boot

#### 5. Web Server and API (`main.cpp` - `setupWebServer()`)
- **Port**: 80 (HTTP)
- **Static Files**: Served from SPIFFS filesystem (`data/index.html`)
- **API Endpoints**: RESTful JSON API
  - GET `/api/status` - Complete system status
  - POST `/api/pwm` - Set frequency and/or duty
  - GET `/api/rpm` - Current RPM reading
  - POST `/api/pole-pairs` - Configure pole pairs
  - POST `/api/save` - Save settings to EEPROM
  - POST `/api/load` - Load settings from EEPROM
  - GET/POST `/api/config` - UI customization
- **Response Format**: `{success: true/false, message: "..."}`
- **CORS**: All endpoints include Access-Control-Allow-Origin headers

#### 6. RGB LED Status Indicator (`main.cpp` - LED control functions)
- **Hardware**: WS2812 RGB LED on GPIO 48 (built-in on ESP32-S3-DevKitC-1)
- **Functions**:
  - `setStatusLED(r, g, b)` - Set solid color
  - `setStatusLEDOff()` - Turn off LED
  - `setStatusLEDBlink(r, g, b)` - Set blinking color
  - `updateLEDBlink(interval)` - Update blink state in loop()
- **Status Indication**:
  - **Blue slow blink (1 Hz)**: BLE provisioning mode, waiting for credentials
  - **Yellow fast blink (200ms)**: WiFi connecting
  - **Green solid**: WiFi connected and system running
  - **Red blink (500ms)**: WiFi disconnected during operation

### File Organization

```
FW/
├── src/
│   ├── main.cpp              # Main application logic, state machine, PWM, RPM, web server
│   └── ble_provisioning.cpp  # BLE provisioning implementation
├── include/
│   ├── ble_provisioning.h    # BLE provisioning header
│   └── motor_control.h       # Motor control definitions (if present)
├── data/
│   └── index.html            # Web dashboard interface (uploaded to SPIFFS)
├── platformio.ini            # Build configuration
└── README.md                 # User documentation
```

### Critical Implementation Details

#### PWM Edge Cases
When modifying PWM code, ALWAYS handle these special cases:
```cpp
// 0% duty: Stop PWM, set GPIO LOW
if (duty <= 0.0) {
    ledc_stop(PWM_MODE, PWM_CHANNEL, 0);
    pinMode(PWM_OUTPUT_PIN, OUTPUT);
    digitalWrite(PWM_OUTPUT_PIN, LOW);
}
// 100% duty: Stop PWM, set GPIO HIGH
else if (duty >= 100.0) {
    ledc_stop(PWM_MODE, PWM_CHANNEL, 1);
    pinMode(PWM_OUTPUT_PIN, OUTPUT);
    digitalWrite(PWM_OUTPUT_PIN, HIGH);
}
// Normal range: Use LEDC PWM
else {
    // Re-attach LEDC and set duty value
}
```

#### BLE and WiFi Coexistence
The system keeps BLE active alongside WiFi:
- BLE loop continues in SYSTEM_WIFI_CONNECTED and SYSTEM_RUNNING states
- This allows receiving "START_WEB" command and future BLE commands
- Do NOT call `bleProvisioning.end()` or `BLEDevice::deinit()` after WiFi connection

#### Settings Save/Load Flow
When adding new settings:
1. Add field to `MotorSettings` struct in `main.cpp`
2. Update `saveSettings()` to persist the new field
3. Update `loadSettings()` to restore the new field with a default value
4. Add API endpoint to GET/POST the new setting
5. Update web interface to display and control the setting

#### Web Dashboard API Integration
Frontend expects specific response format:
```javascript
// Backend sends
{success: true, message: "Operation completed"}

// Frontend checks
if (data.success) { /* success */ }
else { /* error */ }
```
Do NOT use `{status: "ok"}` or other formats - the frontend specifically checks `data.success`.

#### Web Interface JavaScript Variable Naming
**CRITICAL**: The `data/index.html` uses multiple `setInterval()` timers with distinct purposes. Avoid variable name collisions:
- `updateInterval` - System status updates (every 2 seconds)
- `rpmDisplayUpdateInterval` - RPM number display updates (every 1 second)
- `rpmChartUpdateInterval` - RPM chart data fetching (every 100ms when chart is visible)

When adding new intervals, use descriptive names that clearly indicate their purpose. Variable name collisions will cause features to fail silently (e.g., RPM chart not updating).

### Common Development Tasks

#### Adding a New Web API Endpoint
1. Add route handler in `setupWebServer()`:
```cpp
server.on("/api/new-endpoint", HTTP_POST, []() {
    server.sendHeader("Access-Control-Allow-Origin", "*");
    server.sendHeader("Content-Type", "application/json");

    // Process request
    bool success = /* your logic */;

    if (success) {
        server.send(200, "application/json", "{\"success\":true,\"message\":\"Done\"}");
    } else {
        server.send(400, "application/json", "{\"success\":false,\"message\":\"Error\"}");
    }
});
```

2. Add CORS preflight handler if using POST:
```cpp
server.on("/api/new-endpoint", HTTP_OPTIONS, []() {
    server.sendHeader("Access-Control-Allow-Origin", "*");
    server.sendHeader("Access-Control-Allow-Methods", "POST, OPTIONS");
    server.sendHeader("Access-Control-Allow-Headers", "Content-Type");
    server.send(200);
});
```

#### Modifying BLE Commands
BLE command parsing is in `BLEProvisioningCharacteristicCallbacks::onWrite()` in `ble_provisioning.cpp`:
- Format: Simple string commands
- Response: Set characteristic value and call `notify()`
- Always provide feedback to user via characteristic value

When adding new BLE commands:
1. Add command handler in the `onWrite()` method's command parsing section
2. Update the error message string to include the new command
3. Set firmware version via `bleProvisioning.setFirmwareVersion()` if needed
4. Test via BLE app (nRF Connect recommended) to verify response

#### Debugging Tips
1. **Serial Monitor**: Use 115200 baud. The code has extensive debug output with emoji markers:
   - 🔵 BLE events
   - 🌐 Web server events
   - 📡 WiFi events
   - ✅ Success operations
   - ❌ Error conditions

2. **Common Issues**:
   - "index.html not found": SPIFFS not uploaded - run `pio run --target uploadfs`
   - "Web server not responding": Need to send "START_WEB" via BLE first
   - "PWM not accurate at 0% or 100%": Check edge case handling in `setPWMDuty()`
   - "RPM always 0": Check tachometer connections and pole pairs setting

3. **Test Sequence**:
   ```bash
   # 1. Upload and monitor
   pio run --target upload && pio run --target uploadfs && pio device monitor

   # 2. Look for BLE initialization
   # Should see: "✅ BLE Provisioning started successfully"

   # 3. Connect via BLE app (nRF Connect recommended)
   # Enable notifications on characteristic 6e400002-b5a3-f393-e0a9-e50e24dcca9e

   # 4. Send credentials
   # Write: "YourSSID:YourPassword"

   # 5. Monitor connection
   # Should see: "✅ WiFi connected successfully!"

   # 6. Start web server
   # Write: "START_WEB"

   # 7. Access dashboard
   # Navigate to IP shown in serial monitor
   ```

### Pin Configuration (ESP32-S3-DevKitC-1)
- **GPIO 10**: PWM output (motor driver control)
- **GPIO 11**: RPM input (tachometer signal, 3.3V compatible)
- **GPIO 48**: RGB Status LED (WS2812 built-in on ESP32-S3-DevKitC-1)
- **GPIO 19-20**: Reserved for USB (USB D-/D+)
- **Avoid GPIO 0, 3, 45, 46**: Strapping pins

### Important Constants
```cpp
// Firmware version (main.cpp:16)
#define FIRMWARE_VERSION "1.0.0"  // Edit this to update version

// Default values (main.cpp)
#define DEFAULT_FREQUENCY   10000  // 10 kHz
#define DEFAULT_DUTY        0      // 0%
#define DEFAULT_POLE_PAIRS  2
#define DEFAULT_MAX_FREQ    100000 // 100 kHz

// Hardware limits
#define PWM_CHANNEL         LEDC_CHANNEL_0
#define PWM_TIMER           LEDC_TIMER_0
#define PWM_RESOLUTION      LEDC_TIMER_10_BIT
#define RPM_UPDATE_INTERVAL 100    // ms
#define MCPWM_CAP_TIMER_CLK 80000000  // 80MHz APB clock (12.5ns resolution)
```

### Hardware Resources (ESP32-S3-DevKitC-1-N16R8)

**Flash Memory**: 16MB
- Application firmware: ~1.4 MB (current)
- OTA partition: Available for future updates
- SPIFFS filesystem: ~1.5 MB (configurable)
- Available space: ~13 MB for expansion

**PSRAM**: 8MB (OPI Octal SPI)
- Type: OPI PSRAM (higher bandwidth than QPI)
- Accessible via `ESP.getPsramSize()` and `ESP.getFreePsram()`
- Enabled with `BOARD_HAS_PSRAM` build flag
- Use cases:
  - Large JSON document parsing
  - Image/data buffers
  - Audio processing
  - Data logging
  - Future feature expansion

**RAM**: 512KB total
- SRAM0: 192 KB
- SRAM1: 128 KB
- SRAM2: 192 KB
- Current usage: ~67 KB (20.5%)

**CPU**: Dual-core Xtensa LX7
- Frequency: 240 MHz (configurable)
- Core 0: Protocol CPU (WiFi/BLE stack)
- Core 1: Application CPU (main code)

**Verification**: Run the firmware and check serial output for hardware info display showing Flash and PSRAM sizes.

### Firmware Version Management
The firmware version is stored in `main.cpp:16` as `FIRMWARE_VERSION` and is accessible via:
- **BLE Command**: Send `VER` via BLE to receive `VERSION:x.x.x`
- **Web API**: Included in `/api/status` response as `firmwareVersion`
- **Web Dashboard**: Displayed in System Status panel
- **Serial Output**: Printed during BLE initialization

To update the version, edit the `FIRMWARE_VERSION` constant in `main.cpp`.

### Testing Considerations
When making changes, verify:
1. **BLE Provisioning**: Full flow from credentials to web server start
2. **PWM Edge Cases**: Test 0%, 50%, and 100% duty cycles at various frequencies
3. **RPM Measurement**: Verify calculation with known input frequency
4. **Settings Persistence**: Save, reboot, verify auto-load
5. **Web Interface**: All controls functional, API responses correct
6. **Serial Output**: No error messages during normal operation

### Known Limitations
- WiFi is 2.4 GHz only (ESP32-S3 hardware limitation)
- BLE notifications may truncate long strings (use "IP" command for full IP address)
- SPIFFS has limited space (~1.5 MB default) - keep web files minimal (expandable with 16MB Flash)
- Maximum PWM frequency depends on desired resolution (trade-off)
- RPM measurement requires 3.3V compatible tachometer signal
- **ESP32-S3 Specific**:
  - First upload may require holding BOOT button to enter download mode
  - USB-CDC mode: Serial port may disconnect/reconnect after firmware upload
  - GPIO 19-20 reserved for USB functionality when USB-CDC enabled
  - MCPWM API uses 80 MHz APB clock for capture timing
- **PSRAM (N16R8)**:
  - PSRAM is slower than internal SRAM (~40 MB/s vs ~200 MB/s)
  - Best for large buffers, not for high-frequency access
  - Slightly higher power consumption when enabled
  - Verify PSRAM detection via serial output on boot

### Code Style Notes
- Use `Serial.printf()` with emoji markers for user-friendly debug output
- All timing uses `millis()` for non-blocking operation
- Callbacks used extensively to decouple BLE provisioning from main logic and for MCPWM capture events
- State machine pattern for system state management
- Preferences API for EEPROM-style storage (not raw EEPROM)
- ESP-IDF driver APIs (LEDC, MCPWM) used directly for hardware peripherals, bypassing Arduino abstractions where needed for precision