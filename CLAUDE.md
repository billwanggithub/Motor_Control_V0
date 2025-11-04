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
- **RGB LED status indicator** (WS2812 on GPIO 48) with adjustable brightness
- **CDC Console** for serial command-line control and settings management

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
  - `"LED:value"` - Set RGB LED brightness (0-255, returns `LED_BRIGHTNESS:value`)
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
  - RGB LED brightness (0-255)
  - WiFi credentials (SSID and password)
- **Auto-load**: Settings automatically restored on boot
- **Security Note**: WiFi password stored in plaintext in EEPROM - suitable for development/testing

#### 5. Web Server and API (`main.cpp` - `setupWebServer()`)
- **Port**: 80 (HTTP)
- **Static Files**: Served from SPIFFS filesystem (`data/index.html`)
- **API Endpoints**: RESTful JSON API
  - GET `/api/status` - Complete system status (includes `ledBrightness`)
  - POST `/api/pwm` - Set frequency and/or duty
  - GET `/api/rpm` - Current RPM reading
  - POST `/api/pole-pairs` - Configure pole pairs
  - GET/POST `/api/led-brightness` - Get/Set RGB LED brightness (0-255)
  - POST `/api/save` - Save settings to EEPROM
  - POST `/api/load` - Load settings from EEPROM
  - GET/POST `/api/config` - UI customization
- **Response Format**: `{success: true/false, message: "..."}`
- **CORS**: All endpoints include Access-Control-Allow-Origin headers

#### 6. RGB LED Status Indicator (`main.cpp` - LED control functions)
- **Hardware**: WS2812 RGB LED on GPIO 48 (built-in on ESP32-S3-DevKitC-1)
- **Library**: Adafruit_NeoPixel
- **Functions**:
  - `setStatusLED(r, g, b)` - Set solid color
  - `setStatusLEDOff()` - Turn off LED
  - `setStatusLEDBlink(r, g, b)` - Set blinking color
  - `updateLEDBlink(interval)` - Update blink state in loop()
  - `setLEDBrightness(brightness)` - Set global brightness (0-255, default 25)
- **Status Indication**:
  - **Blue slow blink (1 Hz)**: BLE provisioning mode, waiting for credentials
  - **Yellow fast blink (200ms)**: WiFi connecting
  - **Green solid**: WiFi connected and system running
  - **Red blink (500ms)**: WiFi disconnected during operation
- **Brightness Control**: Adjustable via Web UI, BLE, or CDC Console; persisted to EEPROM

#### 7. CDC Console Command Interface (`main.cpp` - `processConsoleCommand()`)
- **Access**: Via USB-CDC serial port (115200 baud)
- **Command Parser**: Simple text-based command system with `processConsoleCommand()`
- **Independence**: Fully functional without BLE - can configure entire system via serial
- **Available Commands**:
  - `help` - Display all available commands
  - `status` / `show` - Display comprehensive system settings in formatted table
  - `set <param> <value>` - Modify settings:
    - `set pwm_freq <Hz>` - PWM frequency (10-500000)
    - `set pwm_duty <%>` - PWM duty cycle (0-100)
    - `set led_brightness <0-255>` - RGB LED brightness
    - `set pole_pairs <1-12>` - Motor pole pairs
    - `set max_freq <Hz>` - Maximum frequency limit
    - `set wifi_ssid <ssid>` - Set WiFi SSID (saved to EEPROM)
    - `set wifi_password <password>` - Set WiFi password (saved to EEPROM)
  - `save` - Persist all settings to EEPROM
  - `load` - Restore settings from EEPROM
  - `reset` - Reset all settings to factory defaults
  - `wifi <ssid> <password>` - Set WiFi credentials and connect immediately
  - `wifi connect` - Connect using saved WiFi credentials
  - `ip` - Display current IP address, gateway, subnet, DNS
  - `start_web` - Manually start web server (requires WiFi connection)
- **Output Format**: User-friendly with emoji markers and formatted tables
- **Error Handling**: Clear error messages with usage hints
- **Typical Workflow**: `set wifi_ssid` → `set wifi_password` → `save` → `wifi connect` → `ip` → `start_web`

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
1. Add field to `MotorSettings` struct in `main.cpp` (line ~48)
2. Add default constant at top of file (e.g., `#define DEFAULT_NEW_SETTING value`)
3. Update `saveSettings()` to persist the new field using `preferences.put*()` (line ~1164)
4. Update `loadSettings()` to restore the new field with `preferences.get*()` (line ~1182)
5. Add to `getSystemStatus()` if needed for `/api/status` endpoint (line ~1213)
6. Add API endpoint to GET/POST the new setting in `setupWebServer()` (line ~520)
7. Update web interface (`data/index.html`) to display and control the setting
8. Add BLE command if needed in `ble_provisioning.cpp::onWrite()` (line ~235)
9. Add CDC Console command if needed in `processConsoleCommand()` (line ~1349)
10. Update `printSystemSettings()` to display the new setting (line ~1297)
11. Update `printConsoleHelp()` to document the command (line ~1269)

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
BLE command parsing is in `BLEProvisioningCharacteristicCallbacks::onWrite()` in `ble_provisioning.cpp` (line ~235):
- Format: Simple string commands
- Response: Set characteristic value and call `notify()`
- Always provide feedback to user via characteristic value

When adding new BLE commands:
1. Add external function declaration at top of `ble_provisioning.cpp` if calling `main.cpp` functions
2. Add command handler in the `onWrite()` method's command parsing section using `if/else if` chain
3. Update the error message string to include the new command (line ~330)
4. Provide clear response format (e.g., `COMMAND_NAME:value`)
5. Test via BLE app (nRF Connect recommended) to verify response

Example pattern:
```cpp
else if (value.startsWith("CMD:")) {
    String param = value.substring(4);
    // Process command
    String response = "CMD_RESULT:" + result;
    pCharacteristic->setValue(std::string(response.c_str()));
    pCharacteristic->notify();
    Serial.printf("📡 Command processed: %s\n", result.c_str());
}
```

#### Adding CDC Console Commands
Console command parsing is in `processConsoleCommand()` in `main.cpp` (line ~1349):
- Commands are case-insensitive and trimmed automatically
- Use `if/else if` chain for command matching
- Helper functions: `printConsoleHelp()` (line ~1269) and `printSystemSettings()` (line ~1297)
- Special function: `manualStartWebServer()` (line ~430) for starting web server manually

When adding new console commands:
1. Add command handler in `processConsoleCommand()` using `if (command == "...")` pattern
2. Update `printConsoleHelp()` to document the new command
3. Update `printSystemSettings()` if adding a new displayable setting
4. Provide clear feedback with emoji markers (✅ success, ❌ error, ⚠️ warning, 💡 hint)
5. Test via serial monitor at 115200 baud

Example pattern:
```cpp
// In processConsoleCommand()
if (command == "mycommand") {
    // Process command
    Serial.println("✅ Command executed successfully!");
    return;
}

// In printConsoleHelp()
Serial.println("  mycommand                      - Description of command");
```

**CDC Console Development Testing**:
You can develop and test without BLE by using CDC Console exclusively:
1. Upload firmware: `pio run --target upload`
2. Open serial monitor: `pio device monitor --baud 115200`
3. Configure WiFi: `set wifi_ssid MySSID` → `set wifi_password MyPass` → `save`
4. Connect: `wifi connect`
5. Check IP: `ip`
6. Start server: `start_web`
7. Access dashboard in browser

#### Debugging Tips
1. **Serial Monitor**: Use 115200 baud. The code has extensive debug output with emoji markers:
   - 🔵 BLE events
   - 🌐 Web server events
   - 📡 WiFi events
   - 💡 LED brightness events
   - ✅ Success operations
   - ❌ Error conditions

2. **CDC Console Testing**: The `help` command shows all available commands. Use `status` to see current system state. All commands provide immediate feedback.

3. **Common Issues**:
   - "index.html not found": SPIFFS not uploaded - run `pio run --target uploadfs`
   - "Web server not responding": Use CDC `start_web` command or send "START_WEB" via BLE
   - "WiFi not connecting": Check saved credentials with `status` command; use `wifi connect` to retry
   - "Cannot start web server": Ensure WiFi is connected first - use `ip` command to verify
   - "PWM not accurate at 0% or 100%": Check edge case handling in `setPWMDuty()`
   - "RPM always 0": Check tachometer connections and pole pairs setting
   - "LED brightness not changing": Check that `setLEDBrightness()` is called after changing `motorSettings.ledBrightness`
   - "Console commands not working": Verify serial monitor is at 115200 baud and sending newline characters
   - "Saved WiFi not auto-connecting": System waits for manual connection via BLE or CDC Console

4. **Test Sequence (CDC Console Method - No BLE Required)**:
   ```bash
   # 1. Upload and monitor
   pio run --target upload && pio run --target uploadfs && pio device monitor

   # 2. Look for initialization and settings load
   # Should see: "✅ Settings loaded: ... LED Brightness=25"
   # Should see: "📡 Saved WiFi SSID: ..." (if previously saved)

   # 3. Configure via CDC Console
   set wifi_ssid YourSSID
   set wifi_password YourPassword
   save                    # Persist to EEPROM
   wifi connect            # Connect to WiFi
   ip                      # Verify IP address
   start_web               # Start web server

   # 4. Access dashboard
   # Navigate to IP shown by 'ip' command
   # Test all controls including LED brightness slider

   # 5. Test persistence
   # Press RESET button or re-upload firmware
   # Type: status          # Should show saved WiFi credentials
   # Type: wifi connect    # Should connect using saved credentials
   ```

5. **Test Sequence (BLE Method - Traditional)**:
   ```bash
   # 1. Upload and monitor
   pio run --target upload && pio run --target uploadfs && pio device monitor

   # 2. Connect via BLE app (nRF Connect recommended)
   # Enable notifications on characteristic 6e400002-b5a3-f393-e0a9-e50e24dcca9e

   # 3. Send credentials via BLE
   # Write: "YourSSID:YourPassword"

   # 4. Monitor connection
   # Should see: "✅ WiFi connected successfully!"

   # 5. Start web server via BLE
   # Write: "START_WEB"

   # 6. Access dashboard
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
#define DEFAULT_FREQUENCY      10000  // 10 kHz
#define DEFAULT_DUTY           0      // 0%
#define DEFAULT_POLE_PAIRS     2
#define DEFAULT_MAX_FREQ       100000 // 100 kHz
#define DEFAULT_LED_BRIGHTNESS 25     // RGB LED brightness (0-255)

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
1. **CDC Console Workflow**: Full flow without BLE - `set wifi_ssid` → `set wifi_password` → `save` → `wifi connect` → `start_web`
2. **BLE Provisioning**: Full flow from credentials to web server start
3. **BLE Commands**: Test all commands (IP, VER, LED:value) via nRF Connect
4. **CDC Console Commands**: Test help, status, set commands, save/load/reset, ip, start_web
5. **PWM Edge Cases**: Test 0%, 50%, and 100% duty cycles at various frequencies
6. **RPM Measurement**: Verify calculation with known input frequency
7. **Settings Persistence**: Save, reboot, verify auto-load (including WiFi credentials and LED brightness)
8. **Web Interface**: All controls functional, API responses correct, LED brightness slider
9. **Multi-Interface Consistency**: Change setting via one interface (Web/BLE/CDC), verify via others
10. **WiFi Credential Persistence**: Save via CDC, reboot, connect via `wifi connect`
11. **Serial Output**: No error messages during normal operation

### Known Limitations
- WiFi is 2.4 GHz only (ESP32-S3 hardware limitation)
- BLE notifications may truncate long strings (use CDC `ip` command or BLE "IP" command for full address)
- SPIFFS has limited space (~1.5 MB default) - keep web files minimal (expandable with 16MB Flash)
- Maximum PWM frequency depends on desired resolution (trade-off)
- RPM measurement requires 3.3V compatible tachometer signal
- WiFi credentials stored in plaintext in EEPROM - suitable for development/testing, not production
- System does not auto-connect to saved WiFi on boot - requires manual `wifi connect` or BLE provisioning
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