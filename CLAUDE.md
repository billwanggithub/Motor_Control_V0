# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

This is an ESP32-S3-based motor control system with PWM generation, RPM monitoring, BLE WiFi provisioning, and a web-based dashboard. The firmware runs on **ESP32-S3-DevKitC-1-N16R8** (16MB Flash + 8MB PSRAM) and provides:
- PWM control (10 Hz - 500 kHz) with adaptive resolution using MCPWM peripheral
- RPM measurement via **MCPWM capture peripheral** (80 MHz hardware timer, 12.5ns resolution) with configurable pole pairs
- BLE provisioning for WiFi credentials
- **WiFi AP mode with Captive Portal** - Device can act as standalone hotspot with auto-popup control interface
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
The upload port is configured in `platformio.ini` as `upload_port = COM24`. Update this if using a different port.

## Architecture Overview

### System States and Flow

The system operates through distinct states managed in `main.cpp`:

1. **SYSTEM_BLE_PROVISIONING**: Initial state at power-up
   - BLE advertising active, WiFi disabled
   - Waiting for WiFi credentials via BLE or CDC Console
   - **RGB LED**: slow blink blue (1 Hz)

2. **SYSTEM_WIFI_CONNECTING**: After receiving credentials
   - Attempting WiFi connection (30 second timeout)
   - **RGB LED**: fast blink yellow (5 Hz)

3. **SYSTEM_WIFI_CONNECTED**: WiFi connected, web server NOT started
   - Waiting for manual "START_WEB" command via BLE or CDC Console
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
- **Commands**: `"ssid:password"`, `"START_WEB"`, `"IP"`, `"VER"`, `"LED:value"`, `"AP:ON/OFF/STATUS"`
- **State Machine**: Manages provisioning flow with callbacks to main application
- **Persistent Operation**: BLE remains active after WiFi connection for future commands

#### 2. PWM Generation (`main.cpp` - `setPWMFrequency()` and `setPWMDuty()`)
- **Hardware**: ESP32-S3 **MCPWM peripheral (UNIT_1)** on **GPIO 10**
- **CRITICAL**: Uses MCPWM instead of LEDC for glitch-free frequency switching
- **Frequency Range**: 10 Hz - 500 kHz
- **Resolution**: 0.01% duty cycle accuracy (MCPWM timer-based)
- **Cycle-Synchronized Updates** (CRITICAL for signal continuity):
  - Uses `mcpwm_set_frequency()` for dynamic frequency changes without timer reinitialization
  - Uses `mcpwm_set_duty()` + `mcpwm_set_duty_type()` for duty changes
  - PWM changes occur only at the start of next PWM cycle (no mid-cycle glitches)
  - Maximum update latency: one PWM period (e.g., 0.1ms at 10kHz)
  - **NO GLITCHES** - Verified with oscilloscope
- **Change Detection**: Skips redundant hardware updates if value unchanged (performance optimization)
- **Legacy**: LEDC version backed up to `src/main.cpp.ledc_backup` (had glitches during frequency changes)

#### 3. RPM Measurement (`main.cpp` - `setupRPMCounter()` and `updateRPM()`)
- **Hardware**: ESP32-S3 **MCPWM capture peripheral** (CAP0) on **GPIO 11**
- **Capture Timer**: 80 MHz APB clock hardware timer (12.5ns resolution)
- **Callback-driven**: ISR `mcpwm_capture_callback()` processes rising edge captures
- **Calculation**: `RPM = (Frequency × 60) / Pole Pairs`
- **Timeout**: Sets RPM to 0 if no signal for >1 second
- **Configurable Pole Pairs**: 1-12 pole pairs, default 2

#### 4. Settings Persistence (`main.cpp` - `saveSettings()` and `loadSettings()`)
- **Storage**: ESP32 Preferences API (EEPROM-style), namespace "motor_ctrl"
- **Saved Parameters**: PWM frequency/duty, pole pairs, max frequency, step sizes, UI customization, language, LED brightness, WiFi credentials
- **Auto-load**: Settings automatically restored on boot
- **Security Note**: WiFi password stored in plaintext - suitable for development/testing only

#### 5. Web Server and API (`main.cpp` - `setupWebServer()`)
- **Port**: 80 (HTTP)
- **Static Files**: Served from SPIFFS filesystem (`data/index.html`)
- **API Endpoints**:
  - GET `/api/status` - Complete system status
  - POST `/api/pwm` - Set frequency and/or duty
  - GET `/api/rpm` - Current RPM reading
  - POST `/api/pole-pairs` - Configure pole pairs
  - GET/POST `/api/led-brightness` - LED brightness control
  - GET/POST `/api/ap-mode` - AP mode control and status
  - POST `/api/save` / `/api/load` - Settings management
  - GET/POST `/api/config` - UI customization
- **Response Format**: `{success: true/false, message: "..."}` (frontend specifically checks `data.success`)
- **CORS**: All endpoints include Access-Control-Allow-Origin headers

#### 6. RGB LED Status Indicator (`main.cpp`)
- **Hardware**: WS2812 RGB LED on GPIO 48 (built-in on ESP32-S3-DevKitC-1)
- **Functions**: `setStatusLED()`, `setStatusLEDOff()`, `setStatusLEDBlink()`, `updateLEDBlink()`, `setLEDBrightness()`
- **Status Colors**:
  - Blue slow blink (1 Hz): BLE provisioning mode
  - Yellow fast blink (200ms): WiFi connecting
  - Green solid: WiFi connected and running
  - Red blink (500ms): WiFi disconnected
- **Brightness Control**: 0-255, adjustable via Web UI, BLE, or CDC Console; persisted to EEPROM

#### 7. CDC Console Command Interface (`main.cpp` - `processConsoleCommand()`)
- **Access**: Via USB-CDC serial port (115200 baud)
- **Independence**: Fully functional without BLE - can configure entire system via serial
- **Key Commands**:
  - `help` - Display all commands
  - `status` / `show` - Display comprehensive settings
  - `set <param> <value>` - Modify settings (pwm_freq, pwm_duty, led_brightness, pole_pairs, max_freq, wifi_ssid, wifi_password)
  - `save` / `load` / `reset` - Settings management
  - `wifi <ssid> <password>` or `wifi connect` - WiFi connection
  - `ip` - Display network info
  - `start_web` - Start web server
  - `ap on/off/status` - Control WiFi AP mode
- **Typical Workflow**: `set wifi_ssid` → `set wifi_password` → `save` → `wifi connect` → `ip` → `start_web`

#### 8. WiFi AP Mode with Captive Portal (`main.cpp` - `setupWiFiAP()`, `stopWiFiAP()`)
- **Hardware**: ESP32-S3 WiFi peripheral in AP (Access Point) mode
- **Default SSID**: "ESP32_Motor_Control"
- **Default Password**: "12345678"
- **IP Address**: 192.168.4.1 (fixed)
- **DHCP Range**: 192.168.4.2 - 192.168.4.5 (up to 4 clients)
- **DNS Server**: Wildcard DNS on port 53 redirects all queries to 192.168.4.1
- **Captive Portal**: Auto-popup control interface when devices connect
- **Detection Endpoints**: Supports Android (`/generate_204`, `/gen_204`, `/mobile/status.php`), iOS (`/hotspot-detect.html`), Windows (`/ncsi.txt`)
- **AP+STA Mode**: Can simultaneously act as hotspot and connect to router
- **Default State**: AP mode enabled by default, auto-starts on boot
- **Persistence**: AP mode setting saved to EEPROM
- **Control Methods**: CDC Console (`ap on/off/status`), BLE (`AP:ON/OFF/STATUS`), Web API (`/api/ap-mode`)
- **Use Cases**: Standalone operation without router, field testing, factory setup
- **See**: `AP_MODE_CAPTIVE_PORTAL_MEMO.md` for complete technical documentation

### File Organization

```
FW/
├── src/
│   ├── main.cpp                    # Main application logic, state machine, PWM, RPM, web server, AP mode
│   ├── main.cpp.ledc_backup        # Deprecated LEDC version (had glitches)
│   └── ble_provisioning.cpp        # BLE provisioning implementation
├── include/
│   ├── ble_provisioning.h          # BLE provisioning header
│   └── motor_control.h             # Motor control definitions (if present)
├── data/
│   ├── index.html                  # Main dashboard (uploaded to SPIFFS) - primary control interface
│   └── settings.html               # Settings page (uploaded to SPIFFS) - system configuration
├── platformio.ini                  # Build configuration
├── CLAUDE.md                       # Development guide (this file)
├── PWM_FREQUENCY_CHANGE_FIX.md     # Technical doc: PWM glitch fix using MCPWM
├── LANGUAGE_FIX_MEMO.md            # Technical doc: Language persistence fix (2025-11-04)
├── AP_MODE_CAPTIVE_PORTAL_MEMO.md  # Technical doc: WiFi AP mode and Captive Portal (2025-11-05)
├── TODO_MEMO.md                    # Development notes and issue tracking
└── README.md                       # User documentation (Traditional Chinese)
```

### Critical Implementation Details

#### ⚠️ PWM Cycle-Synchronized Updates (ALWAYS Use)
**All PWM duty and frequency changes MUST use the MCPWM API** to ensure updates occur at cycle boundaries:
```cpp
// CORRECT: Use MCPWM API for cycle-synchronized updates
mcpwm_set_frequency(PWM_MCPWM_UNIT, PWM_MCPWM_TIMER, frequency);  // Dynamic frequency change
mcpwm_set_duty(PWM_MCPWM_UNIT, PWM_MCPWM_TIMER, MCPWM_OPR_A, duty);  // Duty change
mcpwm_set_duty_type(PWM_MCPWM_UNIT, PWM_MCPWM_TIMER, MCPWM_OPR_A, MCPWM_DUTY_MODE_0);  // Apply

// DEPRECATED: LEDC version (backed up to main.cpp.ledc_backup)
// Had glitches during frequency changes due to timer reinitialization requirement
```

**Why MCPWM instead of LEDC**:
- ✅ **MCPWM**: Motor control peripheral, supports dynamic frequency changes without timer reinitialization
- ✅ **Glitch-free**: Hardware applies changes at cycle boundaries automatically
- ✅ **No interruption**: PWM output continues during frequency/duty changes
- ❌ **LEDC**: LED control peripheral, requires full timer reinitialization for frequency changes, causing glitches

**CRITICAL: Change Detection Required** (Added 2025-11-04)
To prevent unnecessary hardware reconfiguration (performance optimization), both `setPWMFrequency()` and `setPWMDuty()` implement change detection:
```cpp
// Save old value BEFORE comparison
uint32_t oldFrequency = motorSettings.frequency;
if (frequency == oldFrequency) {
    return;  // Skip if unchanged
}
motorSettings.frequency = frequency;  // Update after check
```

**Key Point**: Comparison must happen **BEFORE** updating `motorSettings`, otherwise it will always skip the update.

This is especially important for Web interface control, which sends all parameters on every update. Without change detection, unnecessary hardware updates would waste CPU cycles.

#### BLE and WiFi Coexistence
The system keeps BLE active alongside WiFi:
- BLE loop continues in SYSTEM_WIFI_CONNECTED and SYSTEM_RUNNING states
- This allows receiving "START_WEB" command and future BLE commands
- Do NOT call `bleProvisioning.end()` or `BLEDevice::deinit()` after WiFi connection

#### WiFi AP Mode and Web Server Integration
**CRITICAL**: The web server must process requests regardless of system state when in AP mode:
- `server.handleClient()` is called at the top of `loop()` unconditionally if `webServerStarted` is true
- This is essential because AP-only mode keeps system in `SYSTEM_BLE_PROVISIONING` state
- Without this, HTTP requests would never be processed when only AP mode is active
- `dnsServer.processNextRequest()` must also run in every loop iteration when `apModeActive` is true

**WiFi Mode Selection**:
```cpp
// AP only mode
if (apModeEnabled && !connectingToSTA) {
    WiFi.mode(WIFI_AP);
}

// AP+STA dual mode (when connecting to router while AP is active)
if (apModeActive && connectingToSTA) {
    WiFi.mode(WIFI_AP_STA);  // Preserve AP functionality
}
```

#### Settings Save/Load Flow
When adding new settings:
1. Add field to `MotorSettings` struct in `main.cpp` (line ~48)
2. Add default constant at top of file (e.g., `#define DEFAULT_NEW_SETTING value`)
3. Update `saveSettings()` using `preferences.put*()` (line ~1272)
4. Update `loadSettings()` using `preferences.get*()` (line ~1299)
5. Add to `getSystemStatus()` if needed for `/api/status` endpoint (line ~1341)
6. Add API endpoint in `setupWebServer()` (line ~563)
7. Update web interface (`data/index.html`) UI controls
8. Add BLE command in `ble_provisioning.cpp::onWrite()` (line ~235) if needed
9. Add CDC Console command in `processConsoleCommand()` (line ~1456) if needed
10. Update `printSystemSettings()` (line ~1402) and `printConsoleHelp()` (line ~1369) if needed

#### Web Dashboard API Integration
Frontend expects specific response format - do NOT use `{status: "ok"}`:
```javascript
{success: true, message: "Operation completed"}  // ✅ Correct
{status: "ok"}                                   // ❌ Wrong - frontend won't recognize
```

#### Web Interface JavaScript Variable Naming
**CRITICAL**: The `data/index.html` uses multiple `setInterval()` timers. Avoid variable name collisions:
- `updateInterval` - System status updates (every 2 seconds)
- `rpmDisplayUpdateInterval` - RPM number display updates (every 1 second)
- `rpmChartUpdateInterval` - RPM chart data fetching (every 100ms when chart is visible)

#### Web Interface Language Management (CRITICAL - Updated 2025-11-04)
**Language Setting Architecture**:
- **Single Source of Truth**: Language is ONLY set on main page (`index.html`)
- **Settings page is read-only**: `settings.html` displays current language but provides no selector
- **Load order is critical**: Language must load FIRST in `init()` using `async/await` before other initialization
- **Backend is authoritative**: Always load language from `/api/config` (EEPROM), NOT localStorage

**Key Implementation Rules**:
1. **Main Page (`index.html`)**:
   - `init()` function MUST be `async`
   - Language loads via `await fetch('/api/config')` BEFORE other setup
   - `applyLanguage(lang, saveToBackend)` has second parameter:
     - `saveToBackend = false` (default) - for loading/syncing, doesn't save to API
     - `saveToBackend = true` - for user-initiated changes, saves to EEPROM via API
   - Language selector event: `applyLanguage(value, true)` to save changes
   - Console logs help debug: `✅ Language loaded from backend: zh-CN`

2. **Settings Page (`settings.html`)**:
   - NO language selector UI
   - Loads language from `/api/config` on init (read-only)
   - Listens to `localStorage` 'language' event for cross-page sync from main page
   - Updates display via `updateLanguageDisplay()` when main page changes language

**Why This Architecture**:
- Avoids language sync issues between pages
- Prevents race conditions where localStorage and EEPROM have different values
- Ensures page refresh always shows correct language from EEPROM
- Single point of control reduces complexity

**Common Pitfalls to Avoid**:
- ❌ Don't save to backend on every `applyLanguage()` call (causes init to overwrite user settings)
- ❌ Don't use localStorage as source of truth (can desync from EEPROM)
- ❌ Don't call `applyLanguage()` synchronously during init (race condition with API fetch)
- ❌ Don't add language selector to settings page (violates single source principle)

### Common Development Tasks

#### Adding a New Web API Endpoint
1. Add route handler in `setupWebServer()` with CORS headers and JSON response format `{success: true/false, message: "..."}`
2. Add CORS preflight handler (HTTP_OPTIONS) if using POST
3. Test with browser or API client

Example:
```cpp
server.on("/api/new-endpoint", HTTP_POST, []() {
    server.sendHeader("Access-Control-Allow-Origin", "*");
    server.sendHeader("Content-Type", "application/json");
    bool success = /* your logic */;
    server.send(success ? 200 : 400, "application/json",
                String("{\"success\":") + (success ? "true" : "false") + ",\"message\":\"...\"}");
});
```

#### Modifying BLE Commands
BLE command parsing is in `BLEProvisioningCharacteristicCallbacks::onWrite()` in `ble_provisioning.cpp` (line ~235):
1. Add external function declaration at top if calling `main.cpp` functions
2. Add command handler using `if/else if` chain
3. Update error message to include new command
4. Set characteristic value and call `notify()` for response
5. Test via BLE app (nRF Connect recommended)

#### Adding CDC Console Commands
Console command parsing is in `processConsoleCommand()` in `main.cpp` (line ~1456):
1. Add command handler using `if (command == "...")` pattern
2. Update `printConsoleHelp()` (line ~1369) to document the command
3. Update `printSystemSettings()` (line ~1402) if adding displayable setting
4. Use emoji markers: ✅ success, ❌ error, ⚠️ warning, 💡 hint
5. Test via serial monitor at 115200 baud

### Testing and Debugging

#### Quick Test Workflow (CDC Console - No BLE Required)
```bash
# 1. Upload and monitor
pio run --target upload && pio run --target uploadfs && pio device monitor

# 2. Configure via CDC Console
set wifi_ssid YourSSID
set wifi_password YourPassword
save                    # Persist to EEPROM
wifi connect            # Connect to WiFi
ip                      # Verify IP address
start_web               # Start web server

# 3. Access dashboard at IP shown
# 4. Test persistence: press RESET, then use 'wifi connect' with saved credentials
```

#### AP Mode Test Workflow (Standalone Operation - No Router Required)
```bash
# 1. Upload and monitor
pio run --target upload && pio run --target uploadfs && pio device monitor

# 2. AP mode auto-starts on boot (default enabled)
# Check serial output for:
# "✅ AP Mode Started Successfully!"
# "📡 AP IP Address: 192.168.4.1"

# 3. Connect phone to WiFi:
# SSID: ESP32_Motor_Control
# Password: 12345678

# 4. Wait for Captive Portal auto-popup (Android/iOS)
# OR manually visit: http://192.168.4.1
# OR visit any URL (e.g., google.com) - auto-redirects

# 5. Test AP mode control:
ap status               # Check AP status
ap off                  # Disable AP mode
ap on                   # Enable AP mode
save                    # Persist setting

# 6. Test dual-mode (AP + STA):
wifi connect            # Connect to router while AP remains active
ip                      # Shows both AP IP (192.168.4.1) and STA IP
```

#### BLE Test Workflow
```bash
# 1. Upload and monitor
pio run --target upload && pio run --target uploadfs && pio device monitor

# 2. Connect via BLE app (nRF Connect)
# 3. Enable notifications on characteristic 6e400002-b5a3-f393-e0a9-e50e24dcca9e
# 4. Send: "YourSSID:YourPassword"
# 5. Send: "START_WEB"
# 6. Access dashboard at IP shown in serial monitor
```

#### Serial Monitor Debug Output
Use 115200 baud. The code has extensive debug output with emoji markers:
- 🔵 BLE events
- 🌐 Web server events
- 📡 WiFi events
- 💡 LED brightness events
- ✅ Success operations
- ❌ Error conditions

#### Common Issues and Solutions
1. **File System Issues**:
   - "index.html not found": Run `pio run --target uploadfs`
   - Check SPIFFS contents via serial debug output

2. **Network Issues**:
   - "WiFi not connecting": Use `status` command to check saved credentials
   - "Cannot start web server": Verify WiFi connection with `ip` command first
   - BLE IP truncation: Use CDC `ip` command or BLE "IP" command for full address

3. **AP Mode Issues**:
   - "Cannot connect to AP": Verify password is "12345678" and phone supports 2.4GHz WiFi
   - "Connected but cannot access web": Disable mobile data, verify IP is 192.168.4.x, try http://192.168.4.1
   - "Captive Portal not auto-popup": Manual workaround - visit any URL (e.g., google.com) or http://192.168.4.1 directly
   - "Web server not responding in AP mode": Check serial output for "server.handleClient()" being called in loop()

4. **PWM/RPM Issues**:
   - "PWM has glitches when changing": Verify using fade service (see "PWM Cycle-Synchronized Updates" section)
   - "RPM always 0": Check tachometer connections (GPIO 11), pole pairs setting, and signal level (3.3V)

5. **Settings Issues**:
   - "Console commands not working": Verify 115200 baud and newline characters enabled
   - "Settings not persisting": Use `save` command after changes
   - "Saved WiFi not auto-connecting": System requires manual `wifi connect` command by design

6. **LED Issues**:
   - "LED brightness not changing": Ensure `setLEDBrightness()` is called after changing `motorSettings.ledBrightness`

#### Testing Checklist
When making changes, verify:
1. CDC Console workflow (full flow without BLE)
2. BLE provisioning flow (credentials → web server start)
3. AP mode functionality (connect → captive portal → web access)
4. AP mode controls (CDC/BLE/Web API all working)
5. AP+STA dual mode (AP active while connected to router)
6. PWM cycle-synchronized updates (use oscilloscope to verify no glitches at cycle boundaries when changing duty/frequency)
7. RPM measurement accuracy (use known input frequency)
8. Settings persistence (save → reboot → verify auto-load, including AP mode setting)
9. Web interface controls and API responses
10. Multi-interface consistency (change via one interface, verify via others)
11. Serial output (no unexpected errors)

### Pin Configuration (ESP32-S3-DevKitC-1)
- **GPIO 10**: PWM output (motor driver control)
- **GPIO 11**: RPM input (tachometer signal, 3.3V compatible)
- **GPIO 48**: RGB Status LED (WS2812 built-in)
- **GPIO 19-20**: Reserved for USB (USB D-/D+)
- **Avoid GPIO 0, 3, 45, 46**: Strapping pins

### Important Constants
```cpp
// Firmware version (main.cpp:16)
#define FIRMWARE_VERSION "1.0.0"

// Default values (main.cpp)
#define DEFAULT_FREQUENCY      10000  // 10 kHz
#define DEFAULT_DUTY           0      // 0%
#define DEFAULT_POLE_PAIRS     2
#define DEFAULT_MAX_FREQ       100000 // 100 kHz
#define DEFAULT_LED_BRIGHTNESS 25     // RGB LED brightness (0-255)
#define DEFAULT_AP_MODE_ENABLED true  // AP mode enabled by default

// WiFi AP configuration (main.cpp)
#define AP_SSID            "ESP32_Motor_Control"
#define AP_PASSWORD        "12345678"
#define AP_DEFAULT_IP      IPAddress(192, 168, 4, 1)
#define AP_GATEWAY         IPAddress(192, 168, 4, 1)
#define AP_SUBNET          IPAddress(255, 255, 255, 0)

// Hardware configuration
#define PWM_CHANNEL         LEDC_CHANNEL_0
#define PWM_TIMER           LEDC_TIMER_0
#define PWM_RESOLUTION      LEDC_TIMER_10_BIT
#define RPM_UPDATE_INTERVAL 100    // ms
#define MCPWM_CAP_TIMER_CLK 80000000  // 80MHz APB clock (12.5ns resolution)
```

### Hardware Resources (ESP32-S3-DevKitC-1-N16R8)

**Flash Memory**: 16MB
- Application firmware: ~1.4 MB (current)
- SPIFFS filesystem: ~1.5 MB (configurable)
- Available: ~13 MB for expansion (OTA, data logging, etc.)

**PSRAM**: 8MB (OPI Octal SPI)
- Higher bandwidth than QPI PSRAM
- Use cases: Large JSON parsing, image buffers, audio processing, data logging
- Note: Slower than internal SRAM (~40 MB/s vs ~200 MB/s) - best for large buffers, not high-frequency access

**RAM**: 512KB SRAM (current usage: ~67 KB / 20.5%)

**CPU**: Dual-core Xtensa LX7 @ 240 MHz
- Core 0: Protocol CPU (WiFi/BLE stack)
- Core 1: Application CPU (main code)

### Known Limitations
- WiFi is 2.4 GHz only (ESP32-S3 hardware limitation)
- BLE notifications may truncate long strings (use CDC `ip` command for full address)
- SPIFFS has ~1.5 MB default space (expandable with 16MB Flash)
- Maximum PWM frequency depends on desired resolution (trade-off)
- RPM measurement requires 3.3V compatible tachometer signal
- WiFi credentials stored in plaintext in EEPROM - suitable for development/testing only
- System does not auto-connect to saved WiFi on boot - requires manual `wifi connect` or BLE provisioning
- **AP Mode Limitations**:
  - AP SSID and password are hardcoded in firmware (not user-configurable via UI)
  - Maximum 4 simultaneous client connections
  - No authentication/authorization on web interface
  - HTTP only (no HTTPS encryption)
  - Captive Portal auto-popup reliability varies by device/OS version
- **ESP32-S3 Specific**:
  - First upload may require holding BOOT button to enter download mode
  - USB-CDC mode: Serial port may disconnect/reconnect after firmware upload
  - GPIO 19-20 reserved for USB functionality when USB-CDC enabled
  - PSRAM is slower than SRAM - verify detection via serial output on boot

### Code Style Notes
- Use `Serial.printf()` with emoji markers for user-friendly debug output
- All timing uses `millis()` for non-blocking operation
- Callbacks used extensively to decouple components (BLE provisioning, MCPWM capture)
- State machine pattern for system state management
- Preferences API for EEPROM-style storage (not raw EEPROM)
- ESP-IDF driver APIs (MCPWM) used directly for hardware peripherals for maximum precision
- **MCPWM for PWM Generation**: Uses MCPWM instead of LEDC for glitch-free frequency switching
  - `mcpwm_set_frequency()` for dynamic frequency changes (no timer reinitialization)
  - `mcpwm_set_duty()` + `mcpwm_set_duty_type()` for duty cycle changes
  - Hardware automatically applies changes at PWM cycle boundaries
  - See `PWM_FREQUENCY_CHANGE_FIX.md` for technical details
- **MCPWM for RPM Capture**: MCPWM UNIT_0 used for high-precision tachometer input capture
- **Change Detection**: Always check if value changed before calling hardware APIs (performance optimization)
- auto remove null file