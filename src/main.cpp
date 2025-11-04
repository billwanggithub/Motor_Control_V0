#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include <driver/ledc.h>
#include <driver/mcpwm.h>
#include <SPIFFS.h>
#include <Adafruit_NeoPixel.h>
#include "ble_provisioning.h"

// ESP32-S3: 使用 MCPWM Capture API 進行 RPM 測量
// 提供硬體計時，精確度更高且不受 CPU 負載影響

// Firmware Version
#define FIRMWARE_VERSION "1.0.0"  // Edit this to change firmware version

// ⚠️ WiFi credentials - Replace with your actual values
const char* WIFI_SSID = "billcat";
const char* WIFI_PASSWORD = "0972156072";

// WiFi AP Mode Configuration (Access Point)
#define AP_SSID           "ESP32_Motor_Control"  // AP 模式的 SSID
#define AP_PASSWORD       "12345678"              // AP 模式的密碼（最少 8 字元）
#define AP_DEFAULT_IP     IPAddress(192, 168, 4, 1)  // AP 模式的 IP 位址
#define AP_GATEWAY        IPAddress(192, 168, 4, 1)
#define AP_SUBNET         IPAddress(255, 255, 255, 0) 

// Pin definitions for ESP32-S3-DevKitC-1
#define PWM_OUTPUT_PIN      10    // PWM output to motor driver
#define RPM_INPUT_PIN       11    // Tachometer input from motor
#define STATUS_LED_PIN      48    // Built-in RGB LED (WS2812) on ESP32-S3-DevKitC-1
#define PULSE_OUTPUT_PIN    12    // Pulse output when PWM frequency/duty changes

// PWM Configuration - Using MCPWM for smooth frequency switching
#define PWM_MCPWM_UNIT      MCPWM_UNIT_1       // Use UNIT_1 (UNIT_0 for RPM capture)
#define PWM_MCPWM_TIMER     MCPWM_TIMER_0
#define PWM_MCPWM_GEN       MCPWM0A
#define PWM_BASE_CLK        80000000UL         // 80MHz APB clock
#define PWM_MAX_RESOLUTION  10000              // MCPWM resolution (10000 = 0.01% accuracy)

// RPM Measurement Configuration using MCPWM Capture
#define RPM_UPDATE_INTERVAL 100   // milliseconds
#define MCPWM_UNIT          MCPWM_UNIT_0
#define MCPWM_CAP_CHANNEL   MCPWM_SELECT_CAP0
#define MCPWM_CAP_TIMER_CLK 80000000  // APB clock, typically 80MHz for ESP32-S3

// Default Settings
#define DEFAULT_FREQUENCY   10000 // Hz
#define DEFAULT_DUTY        0     // %
#define DEFAULT_POLE_PAIRS  2
#define DEFAULT_MAX_FREQ    100000 // Hz
#define DEFAULT_LED_BRIGHTNESS 25  // RGB LED 亮度 (0-255)
#define DEFAULT_RPM_UPDATE_RATE 100 // RPM 圖表更新率（毫秒），內部設置不對外公開
#define DEFAULT_PULSE_WIDTH_US 10  // 脈衝寬度（微秒），當 PWM 頻率或占空比改變時
#define DEFAULT_AP_MODE_ENABLED true  // AP 模式預設為開啟

// Structure for motor settings
struct MotorSettings {
    uint32_t frequency = DEFAULT_FREQUENCY;
    float duty = DEFAULT_DUTY;
    uint8_t polePairs = DEFAULT_POLE_PAIRS;
    uint32_t maxFrequency = DEFAULT_MAX_FREQ;
    String title = "GMT Motor Control";
    String subtitle = "PWM Control & RPM Monitor";
    String bleDeviceName = "GMT_Motor_BLE";
    float dutyStepSize = 1.0;      // Default duty step: 1%
    uint32_t freqStepSize = 10;    // Default frequency step: 10 Hz
    String language = "zh-CN";     // Default language: Simplified Chinese ("en" or "zh-CN")
    uint8_t ledBrightness = DEFAULT_LED_BRIGHTNESS;  // RGB LED 亮度 (0-255)
    String wifiSSID = "";          // WiFi SSID（保存的認證）
    String wifiPassword = "";      // WiFi 密碼（保存的認證）
    uint32_t rpmUpdateRate = DEFAULT_RPM_UPDATE_RATE; // RPM 圖表更新率（毫秒），內部設置
    uint16_t pulseWidthUs = DEFAULT_PULSE_WIDTH_US;  // 脈衝寬度（微秒）
    bool apModeEnabled = DEFAULT_AP_MODE_ENABLED;    // AP 模式開關（預設開啟）
};

// Forward declarations
void setupPreferences();
void setupPWM();
void setupRPMCounter();
void setupBLEProvisioning();
void setupWiFiAP();
void stopWiFiAP();
void setupWiFiFromBLE(String ssid, String password);
void connectToWiFi(String ssid, String password);
void setupWebServer();
void setPWMFrequency(uint32_t frequency);
void setPWMDuty(float duty);
void updateRPM();
void saveSettings();
void loadSettings();
String getSystemUptime();
String getSystemStatus();
void onBLECredentialsReceived(String ssid, String password);
void onBLEProvisioningComplete();
void onBLEWebServerStart();  // New callback

// RGB LED 控制函式
void setStatusLED(uint8_t r, uint8_t g, uint8_t b);
void setStatusLEDOff();
void setStatusLEDBlink(uint8_t r, uint8_t g, uint8_t b);
void updateLEDBlink(unsigned long interval);
void setLEDBrightness(uint8_t brightness);

// 脈衝輸出函式
void sendPulseOutput();

// CDC Console 命令處理
void processConsoleCommand(String command);
void printConsoleHelp();
void printSystemSettings();
void manualStartWebServer();

// WiFi AP 事件處理
void WiFiAPEvent(WiFiEvent_t event, WiFiEventInfo_t info);

// System States
enum SystemState {
    SYSTEM_BLE_PROVISIONING,
    SYSTEM_WIFI_CONNECTING,
    SYSTEM_WIFI_CONNECTED,
    SYSTEM_RUNNING
};

// Global variables
MotorSettings motorSettings;
WebServer server(80);
DNSServer dnsServer;
Preferences preferences;

// MCPWM PWM生成相關變數
static uint32_t currentPWMPeriod = 0;     // 當前PWM週期(timer ticks)
static uint32_t currentPWMCompare = 0;    // 當前PWM比較值(duty)
static float lastDutyState = -1.0;        // 追蹤上次 duty 狀態（-1=未初始化）
static bool mcpwmInitialized = false;     // MCPWM是否已初始化

// MCPWM Capture 相關變數
volatile uint32_t lastCaptureValue = 0;
volatile uint32_t capturePeriod = 0;
volatile bool newCaptureAvailable = false;

float currentRPM = 0.0;
float currentInputFrequency = 0.0;  // Real tachometer input frequency in Hz
uint32_t systemStartTime = 0;
bool wifiConnected = false;
bool webServerStarted = false;
bool apModeActive = false;  // AP 模式是否正在運作
SystemState currentSystemState = SYSTEM_BLE_PROVISIONING;

// RGB LED (WS2812) on GPIO 48
Adafruit_NeoPixel statusLED(1, STATUS_LED_PIN, NEO_GRB + NEO_KHZ800);

// Timers
unsigned long lastRPMUpdate = 0;
unsigned long lastStatusUpdate = 0;
unsigned long lastDebugPrint = 0;

void setup() {
    Serial.begin(115200);

    // Wait for USB CDC to connect (important for USB-CDC mode)
    while(!Serial && millis() < 5000) {
        delay(10);
    }
    delay(100);  // Additional delay to ensure connection is stable

    Serial.println("\n\n=== ESP32-S3 Motor PWM Control and RPM Monitor ===");
    Serial.println("🔵 BLE Provisioning Mode");

    // 顯示硬體資訊
    Serial.println("\n📊 硬體資訊：");
    Serial.printf("   晶片型號：%s\n", ESP.getChipModel());
    Serial.printf("   CPU 頻率：%d MHz\n", ESP.getCpuFreqMHz());
    Serial.printf("   Flash 大小：%d MB\n", ESP.getFlashChipSize() / (1024 * 1024));

#ifdef BOARD_HAS_PSRAM
    if (psramFound()) {
        Serial.printf("   ✅ PSRAM：%d MB（可用：%d KB）\n",
                     ESP.getPsramSize() / (1024 * 1024),
                     ESP.getFreePsram() / 1024);
    } else {
        Serial.println("   ⚠️  PSRAM：未檢測到");
    }
#else
    Serial.println("   PSRAM：未啟用");
#endif

    Serial.printf("   可用 Heap：%d KB\n", ESP.getFreeHeap() / 1024);
    Serial.println();

    systemStartTime = millis();
    
    // Initialize SPIFFS
    Serial.println("Initializing SPIFFS...");
    if (!SPIFFS.begin(true)) {
        Serial.println("❌ SPIFFS mount failed");
        return;
    }
    Serial.println("✅ SPIFFS mounted successfully");
    
    // Initialize hardware
    // 初始化脈衝輸出引腳
    pinMode(PULSE_OUTPUT_PIN, OUTPUT);
    digitalWrite(PULSE_OUTPUT_PIN, LOW);
    Serial.printf("✅ Pulse output pin initialized (GPIO %d)\n", PULSE_OUTPUT_PIN);

    // 初始化 RGB LED (WS2812)
    statusLED.begin();
    statusLED.setBrightness(DEFAULT_LED_BRIGHTNESS);  // 使用預設亮度初始化
    setStatusLEDOff();  // 初始化時關閉 LED
    Serial.println("✅ Hardware pins initialized (RGB LED ready)");

    // Setup components
    Serial.println("Setting up preferences...");
    setupPreferences();

    Serial.println("Loading settings...");
    loadSettings();

    // 套用從 EEPROM 載入的 LED 亮度設定
    statusLED.setBrightness(motorSettings.ledBrightness);
    Serial.printf("✅ LED brightness set to %d/255\n", motorSettings.ledBrightness);

    Serial.println("Setting up PWM...");
    setupPWM();

    Serial.println("Setting up RPM counter...");
    setupRPMCounter();

    // Start BLE provisioning
    Serial.println("Setting up BLE provisioning...");
    setupBLEProvisioning();

    // 註冊 WiFi AP 事件監聽器
    WiFi.onEvent(WiFiAPEvent);
    Serial.println("✅ WiFi AP event listener registered");

    // 啟動 WiFi AP 模式（如果已啟用）
    if (motorSettings.apModeEnabled) {
        setupWiFiAP();

        // 如果 AP 啟動成功，立即啟動 Web 伺服器
        if (apModeActive && !webServerStarted) {
            Serial.println("🌐 Starting Web server for AP mode...");
            setupWebServer();
            Serial.println("✅ Web server started for AP mode");
            Serial.printf("🌐 Access dashboard at: http://%s\n", WiFi.softAPIP().toString().c_str());
        }
    }

    // 檢查是否有保存的 WiFi 設定，如果有則自動連接
    if (motorSettings.wifiSSID.length() > 0 && motorSettings.wifiPassword.length() > 0) {
        Serial.println("\n📡 偵測到保存的 WiFi 設定，嘗試自動連接...");
        Serial.printf("🔗 SSID: %s\n", motorSettings.wifiSSID.c_str());

        currentSystemState = SYSTEM_WIFI_CONNECTING;
        connectToWiFi(motorSettings.wifiSSID, motorSettings.wifiPassword);

        // 如果連接成功，自動啟動 Web 伺服器
        if (WiFi.status() == WL_CONNECTED) {
            Serial.println("🌐 WiFi 連接成功，自動啟動 Web 伺服器...");
            setupWebServer();
            currentSystemState = SYSTEM_RUNNING;
            Serial.println("✅ 系統完全啟動！");
            Serial.printf("🌐 存取儀表板：http://%s\n", WiFi.localIP().toString().c_str());
        } else {
            Serial.println("⚠️  WiFi 自動連接失敗，返回 BLE 配置模式");
            currentSystemState = SYSTEM_BLE_PROVISIONING;
        }
    } else {
        Serial.println("🎉 System initialized - waiting for BLE provisioning!");
        Serial.println("📱 Use BLE app to connect and provide WiFi credentials");
        Serial.println("💡 或使用 CDC Console 命令：set wifi_ssid / set wifi_password");
    }
}

void loop() {
    unsigned long currentTime = millis();

    // 處理 DNS 請求（用於 Captive Portal）
    if (apModeActive) {
        dnsServer.processNextRequest();
    }

    // 處理 Web 伺服器請求（無論系統狀態如何，只要 Web 伺服器已啟動）
    if (webServerStarted) {
        server.handleClient();
    }

    // CDC Console 命令處理
    if (Serial.available()) {
        String input = Serial.readStringUntil('\n');
        input.trim();

        // 處理主控台命令
        if (input.length() > 0) {
            processConsoleCommand(input);
        }
    }

    // Handle different system states
    switch (currentSystemState) {
        case SYSTEM_BLE_PROVISIONING:
            // Process BLE provisioning
            bleProvisioning.loop();

            // Update status LED - slow blink (blue) for BLE mode
            setStatusLEDBlink(0, 0, 255);  // 藍色
            updateLEDBlink(1000);  // 1秒閃爍間隔
            break;

        case SYSTEM_WIFI_CONNECTING:
            // WiFi connection in progress - fast blink (yellow)
            setStatusLEDBlink(255, 255, 0);  // 黃色
            updateLEDBlink(200);  // 0.2秒閃爍間隔
            break;
            
        case SYSTEM_WIFI_CONNECTED:
        case SYSTEM_RUNNING:
            // Continue processing BLE in both WIFI_CONNECTED and RUNNING states
            bleProvisioning.loop();

            // Debug print every 10 seconds in WIFI_CONNECTED state
            if (currentSystemState == SYSTEM_WIFI_CONNECTED && currentTime - lastDebugPrint >= 10000) {
                Serial.printf("📊 State: WIFI_CONNECTED | Web Server: %s | IP: %s | BLE: Active\n", 
                             webServerStarted ? "Running" : "Waiting for START_WEB", 
                             WiFi.localIP().toString().c_str());
                lastDebugPrint = currentTime;
            }
            
            // Debug print every 30 seconds in RUNNING state
            if (currentSystemState == SYSTEM_RUNNING && currentTime - lastDebugPrint >= 30000) {
                Serial.printf("✅ State: RUNNING | RPM: %.1f | Web Server: Active | BLE: Active\n", currentRPM);
                lastDebugPrint = currentTime;
            }
            
            // Update RPM reading every 100ms
            if (currentTime - lastRPMUpdate >= RPM_UPDATE_INTERVAL) {
                updateRPM();
                lastRPMUpdate = currentTime;
            }
            
            // Update status LED - solid green when connected and running
            if (wifiConnected) {
                setStatusLED(0, 255, 0);  // 綠色恆亮（已連接並運行）
            } else {
                // WiFi 斷開時閃爍紅色
                setStatusLEDBlink(255, 0, 0);  // 紅色
                updateLEDBlink(500);  // 0.5秒閃爍間隔
            }

            // 更新狀態計時器
            if (currentTime - lastStatusUpdate >= 500) {
                lastStatusUpdate = currentTime;
            }
            break;
    }
    
    delay(10);
}

void setupBLEProvisioning() {
    // Setup BLE provisioning callbacks
    bleProvisioning.setOnCredentialsReceived(onBLECredentialsReceived);
    bleProvisioning.setOnProvisioningComplete(onBLEProvisioningComplete);
    bleProvisioning.setOnWebServerStart(onBLEWebServerStart);  // New callback

    // Set firmware version for BLE VER command
    bleProvisioning.setFirmwareVersion(FIRMWARE_VERSION);

    // Start BLE provisioning with custom device name
    if (bleProvisioning.begin(motorSettings.bleDeviceName)) {
        currentSystemState = SYSTEM_BLE_PROVISIONING;
        Serial.println("✅ BLE Provisioning started successfully");
        Serial.printf("📱 Firmware Version: %s\n", FIRMWARE_VERSION);
    } else {
        Serial.println("❌ BLE Provisioning failed to start");
        // Could fallback to direct WiFi here if needed
    }
}

// WiFi AP Mode Setup (Access Point)
void setupWiFiAP() {
    if (!motorSettings.apModeEnabled) {
        Serial.println("⚠️  AP mode is disabled in settings");
        return;
    }

    Serial.println("\n📡 Starting WiFi AP Mode...");
    Serial.printf("   SSID: %s\n", AP_SSID);
    Serial.printf("   Password: %s\n", AP_PASSWORD);

    // 配置 AP 的 IP 位址
    if (!WiFi.softAPConfig(AP_DEFAULT_IP, AP_GATEWAY, AP_SUBNET)) {
        Serial.println("❌ AP Config Failed!");
        return;
    }

    // 啟動 AP（設定最大連線數為 4）
    bool apStarted = WiFi.softAP(AP_SSID, AP_PASSWORD, 1, 0, 4);

    if (apStarted) {
        apModeActive = true;
        IPAddress IP = WiFi.softAPIP();
        Serial.println("✅ AP Mode Started Successfully!");
        Serial.printf("📡 AP IP Address: %s\n", IP.toString().c_str());
        Serial.printf("📡 AP Subnet: %s\n", WiFi.softAPSubnetMask().toString().c_str());
        Serial.printf("🌐 Connect to WiFi '%s' and access: http://%s\n", AP_SSID, IP.toString().c_str());
        Serial.println("📋 DHCP Server is automatically enabled (IP range: 192.168.4.2 - 192.168.4.5)");

        // 啟動 DNS 伺服器用於 Captive Portal
        // 將所有 DNS 查詢重定向到 AP IP (192.168.4.1)
        const byte DNS_PORT = 53;
        dnsServer.start(DNS_PORT, "*", AP_DEFAULT_IP);
        Serial.println("✅ DNS Server started (Captive Portal enabled)");
        Serial.println("📱 Android devices will auto-open the control page");

        // 如果沒有 STA 連接，設定 LED 為紫色（AP 模式特有顏色）
        if (!wifiConnected) {
            setStatusLED(128, 0, 128);  // 紫色表示 AP 模式運作中
        }
    } else {
        Serial.println("❌ AP Mode Failed to Start!");
        apModeActive = false;
    }
}

// Stop WiFi AP Mode
void stopWiFiAP() {
    if (apModeActive) {
        Serial.println("🔴 Stopping WiFi AP Mode...");
        dnsServer.stop();  // 停止 DNS 伺服器
        WiFi.softAPdisconnect(true);
        apModeActive = false;
        Serial.println("✅ AP Mode Stopped");
        Serial.println("✅ DNS Server stopped");

        // 如果沒有 STA 連接，關閉 LED
        if (!wifiConnected) {
            setStatusLEDOff();
        }
    }
}

// WiFi AP Event Handler
void WiFiAPEvent(WiFiEvent_t event, WiFiEventInfo_t info) {
    switch(event) {
        case ARDUINO_EVENT_WIFI_AP_STACONNECTED:
            {
                // 設備連接到 AP
                wifi_event_ap_staconnected_t* data = (wifi_event_ap_staconnected_t*) &info;
                Serial.println("📱 Device connected to AP!");
                Serial.printf("   MAC Address: %02X:%02X:%02X:%02X:%02X:%02X\n",
                             data->mac[0], data->mac[1], data->mac[2],
                             data->mac[3], data->mac[4], data->mac[5]);
                Serial.printf("   Total connected devices: %d\n", WiFi.softAPgetStationNum());

                // 確保 Web 伺服器已啟動
                if (!webServerStarted) {
                    Serial.println("🌐 Starting Web server for AP client...");
                    setupWebServer();
                }
            }
            break;

        case ARDUINO_EVENT_WIFI_AP_STADISCONNECTED:
            {
                // 設備從 AP 斷開
                wifi_event_ap_stadisconnected_t* data = (wifi_event_ap_stadisconnected_t*) &info;
                Serial.println("📱 Device disconnected from AP");
                Serial.printf("   MAC Address: %02X:%02X:%02X:%02X:%02X:%02X\n",
                             data->mac[0], data->mac[1], data->mac[2],
                             data->mac[3], data->mac[4], data->mac[5]);
                Serial.printf("   Total connected devices: %d\n", WiFi.softAPgetStationNum());
            }
            break;

        default:
            break;
    }
}

void connectToWiFi(String ssid, String password) {
    setupWiFiFromBLE(ssid, password);
}

void onBLECredentialsReceived(String ssid, String password) {
    Serial.printf("📡 Attempting WiFi connection with credentials from BLE\n");
    Serial.printf("🔗 SSID: %s\n", ssid.c_str());
    
    currentSystemState = SYSTEM_WIFI_CONNECTING;
    setupWiFiFromBLE(ssid, password);
}

void setupWiFiFromBLE(String ssid, String password) {
    Serial.printf("🔗 Connecting to WiFi: %s\n", ssid.c_str());

    // 如果 AP 模式已啟動，設定為 AP+STA 模式
    if (apModeActive) {
        WiFi.mode(WIFI_AP_STA);
        Serial.println("📡 Running in AP+STA mode (Access Point + Station)");
    } else {
        WiFi.mode(WIFI_STA);
    }

    WiFi.begin(ssid.c_str(), password.c_str());
    
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 30) {
        delay(500);
        Serial.print(".");
        attempts++;
        
        // Check if we should abort (in case BLE wants to try different credentials)
        if (attempts % 10 == 0) {
            bleProvisioning.loop(); // Allow BLE to process during connection
        }
    }
    
    if (WiFi.status() == WL_CONNECTED) {
        wifiConnected = true;
        currentSystemState = SYSTEM_WIFI_CONNECTED;
        
        Serial.printf("\n✅ WiFi connected successfully!\n");
        Serial.printf("📡 IP Address: %s\n", WiFi.localIP().toString().c_str());
        Serial.printf("🌐 Web Dashboard will be available at: http://%s\n", WiFi.localIP().toString().c_str());
        
        // Notify BLE of successful connection
        bleProvisioning.setConnectionStatus(true);
        
        // DO NOT start web server automatically - wait for BLE command
        Serial.println("📱 WiFi connected! Send 'START_WEB' via BLE to start web server");
    } else {
        Serial.println("\n❌ WiFi connection failed!");
        
        // Notify BLE of failed connection
        bleProvisioning.setConnectionStatus(false, "Connection failed - check credentials");
        
        // Stay in BLE mode for retry
        currentSystemState = SYSTEM_BLE_PROVISIONING;
    }
}

void onBLEWebServerStart() {
    Serial.println("🌐 Web server start command received via BLE");
    
    // Setup and start web server
    Serial.println("🌐 Setting up web server...");
    setupWebServer();
    Serial.println("✅ Web server is now running!");
    Serial.printf("🌐 Access dashboard at: http://%s\n", WiFi.localIP().toString().c_str());
    
    Serial.println("\n🎉 Motor Control System Ready!");
}

void onBLEProvisioningComplete() {
    Serial.println("🔵 BLE Provisioning complete - transitioning to WiFi mode");
    Serial.printf("📊 Current System State: WIFI_CONNECTED -> RUNNING\n");
    
    // Keep BLE running alongside WiFi
    Serial.println("🔵 Keeping BLE services active alongside WiFi...");
    Serial.println("✅ BLE will remain available for future commands");
    
    currentSystemState = SYSTEM_RUNNING;
    Serial.println("✅ System fully operational - BLE and WiFi both active");
    Serial.printf("🌐 Web server accessible at: http://%s\n", WiFi.localIP().toString().c_str());
    Serial.printf("📱 BLE device still accessible: GMT_Motor_BLE\n");
}

// ==================== 脈衝輸出函式 ====================

// 發送脈衝信號（當 PWM 頻率或占空比改變時）
void sendPulseOutput() {
    digitalWrite(PULSE_OUTPUT_PIN, HIGH);
    delayMicroseconds(motorSettings.pulseWidthUs);
    digitalWrite(PULSE_OUTPUT_PIN, LOW);
}

// ==================== RGB LED 控制函式 (ESP32-S3 WS2812) ====================

// 設定 RGB LED 顏色
void setStatusLED(uint8_t r, uint8_t g, uint8_t b) {
    statusLED.setPixelColor(0, statusLED.Color(r, g, b));
    statusLED.show();
}

// 關閉 RGB LED
void setStatusLEDOff() {
    statusLED.setPixelColor(0, statusLED.Color(0, 0, 0));
    statusLED.show();
}

// LED 閃爍控制變數
static unsigned long lastLEDToggle = 0;
static bool ledState = false;
static uint8_t blinkR = 0, blinkG = 0, blinkB = 0;

// 設定 LED 閃爍（需在 loop() 中調用 updateLEDBlink()）
void setStatusLEDBlink(uint8_t r, uint8_t g, uint8_t b) {
    blinkR = r;
    blinkG = g;
    blinkB = b;
}

// 更新 LED 閃爍狀態（在 loop() 中調用）
void updateLEDBlink(unsigned long interval) {
    unsigned long currentMillis = millis();
    if (currentMillis - lastLEDToggle >= interval) {
        lastLEDToggle = currentMillis;
        ledState = !ledState;
        if (ledState) {
            setStatusLED(blinkR, blinkG, blinkB);
        } else {
            setStatusLEDOff();
        }
    }
}

// 設定 LED 亮度 (0-255)
void setLEDBrightness(uint8_t brightness) {
    if (brightness > 255) brightness = 255;  // 限制最大值
    motorSettings.ledBrightness = brightness;
    statusLED.setBrightness(brightness);
    statusLED.show();  // 立即應用變更
    Serial.printf("💡 LED brightness set to %d/255\n", brightness);
}

// 手動啟動 Web 伺服器（用於 CDC Console 測試）
void manualStartWebServer() {
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("❌ Error: WiFi not connected. Cannot start web server.");
        Serial.println("💡 Hint: Use 'wifi connect' or 'set wifi_ssid/wifi_password' first.");
        return;
    }

    if (currentSystemState == SYSTEM_RUNNING) {
        Serial.println("⚠️  Web server is already running.");
        Serial.printf("🌐 Access at: http://%s\n", WiFi.localIP().toString().c_str());
        return;
    }

    Serial.println("🌐 Starting web server manually...");
    setupWebServer();
    server.begin();
    currentSystemState = SYSTEM_RUNNING;
    Serial.println("✅ Web server started successfully!");
    Serial.printf("🌐 Access dashboard at: http://%s\n", WiFi.localIP().toString().c_str());
}

// ==================== 硬體初始化函式 ====================

void setupPreferences() {
    preferences.begin("motor_ctrl", false);
    Serial.println("✅ Preferences initialized");
}

void setupPWM() {
    Serial.println("Initializing MCPWM for PWM generation...");

    // 配置GPIO為MCPWM輸出
    mcpwm_gpio_init(PWM_MCPWM_UNIT, PWM_MCPWM_GEN, PWM_OUTPUT_PIN);
    Serial.printf("✅ MCPWM GPIO配置完成 (GPIO %d -> MCPWM%dA)\n", PWM_OUTPUT_PIN, PWM_MCPWM_TIMER);

    // 配置MCPWM基本參數
    mcpwm_config_t pwm_config = {
        .frequency = motorSettings.frequency,    // PWM frequency
        .cmpr_a = 0,                              // Initial duty 0%
        .cmpr_b = 0,                              // Not used
        .duty_mode = MCPWM_DUTY_MODE_0,          // Active high
        .counter_mode = MCPWM_UP_COUNTER,        // Up counter mode
    };

    esp_err_t result = mcpwm_init(PWM_MCPWM_UNIT, PWM_MCPWM_TIMER, &pwm_config);
    if (result == ESP_OK) {
        mcpwmInitialized = true;
        Serial.println("✅ MCPWM initialized successfully");
    } else {
        Serial.printf("❌ MCPWM initialization failed: %s\n", esp_err_to_name(result));
        return;
    }

    // 設定初始值 - 直接調用 MCPWM API，避免 change detection 跳過初始化
    mcpwm_set_frequency(PWM_MCPWM_UNIT, PWM_MCPWM_TIMER, motorSettings.frequency);
    mcpwm_set_duty(PWM_MCPWM_UNIT, PWM_MCPWM_TIMER, MCPWM_OPR_A, motorSettings.duty);
    mcpwm_set_duty_type(PWM_MCPWM_UNIT, PWM_MCPWM_TIMER, MCPWM_OPR_A, MCPWM_DUTY_MODE_0);

    Serial.printf("✅ PWM initialized: Freq=%d Hz, Duty=%.1f%% (using MCPWM)\n",
                  motorSettings.frequency, motorSettings.duty);
}

// MCPWM Capture 回調函數（在中斷上下文中執行）
static bool IRAM_ATTR mcpwm_capture_callback(mcpwm_unit_t mcpwm,
                                              mcpwm_capture_channel_id_t cap_channel,
                                              const cap_event_data_t *edata,
                                              void *user_data) {
    static uint32_t lastCaptureTime = 0;
    uint32_t currentCaptureTime = edata->cap_value;

    if (lastCaptureTime != 0) {
        // 計算捕獲之間的週期（以 capture timer ticks 為單位）
        if (currentCaptureTime > lastCaptureTime) {
            capturePeriod = currentCaptureTime - lastCaptureTime;
        } else {
            // 處理計時器溢位
            capturePeriod = (UINT32_MAX - lastCaptureTime) + currentCaptureTime + 1;
        }
        newCaptureAvailable = true;
    }
    lastCaptureTime = currentCaptureTime;

    return false;  // 不需要喚醒高優先級任務
}

void setupRPMCounter() {
    Serial.println("初始化 MCPWM Capture 用於 RPM 測量（ESP32-S3）...");

    // 配置 GPIO 為 MCPWM CAP0 功能
    mcpwm_gpio_init(MCPWM_UNIT, MCPWM_CAP_0, RPM_INPUT_PIN);

    Serial.printf("✅ MCPWM GPIO 配置完成（GPIO %d -> CAP0）\n", RPM_INPUT_PIN);

    // 設置 capture 配置
    mcpwm_capture_config_t cap_conf = {
        .cap_edge = MCPWM_POS_EDGE,    // 捕獲上升沿
        .cap_prescale = 1,              // 不分頻，使用完整的 80MHz APB 時鐘
        .capture_cb = mcpwm_capture_callback,  // 設置回調函數
        .user_data = NULL
    };

    // 啟動 capture channel
    esp_err_t ret = mcpwm_capture_enable_channel(MCPWM_UNIT, MCPWM_CAP_CHANNEL, &cap_conf);
    if (ret != ESP_OK) {
        Serial.printf("❌ 啟動 MCPWM capture 失敗: %s\n", esp_err_to_name(ret));
        return;
    }

    Serial.printf("✅ MCPWM Capture 已初始化（GPIO %d，上升沿觸發，%d MHz 計時器）\n",
                  RPM_INPUT_PIN, MCPWM_CAP_TIMER_CLK / 1000000);
}

void setupWebServer() {
    // Debug SPIFFS contents
    Serial.println("🔍 Checking SPIFFS contents:");
    File root = SPIFFS.open("/");
    File file = root.openNextFile();
    while (file) {
        Serial.printf("  Found file: %s (size: %d bytes)\n", file.name(), file.size());
        file = root.openNextFile();
    }

    // ==================== Captive Portal 檢測端點 ====================
    // 測試端點 - 簡單的回應測試連接
    server.on("/test", HTTP_GET, []() {
        Serial.println("🧪 Test endpoint accessed");
        server.send(200, "text/plain", "ESP32 Web Server is working! IP: " + WiFi.softAPIP().toString());
    });

    // Android Captive Portal 檢測 - 返回 200 而不是 302 以觸發彈出
    server.on("/generate_204", HTTP_GET, []() {
        Serial.println("📱 Android Captive Portal detected (generate_204)");
        // 返回 200 + HTML 內容讓 Android 認為有 Captive Portal
        String html = "<!DOCTYPE html><html><head>";
        html += "<meta http-equiv='refresh' content='0;url=http://192.168.4.1/'>";
        html += "</head><body>Redirecting...</body></html>";
        server.send(200, "text/html", html);
    });

    server.on("/gen_204", HTTP_GET, []() {
        Serial.println("📱 Android Captive Portal detected (gen_204)");
        String html = "<!DOCTYPE html><html><head>";
        html += "<meta http-equiv='refresh' content='0;url=http://192.168.4.1/'>";
        html += "</head><body>Redirecting...</body></html>";
        server.send(200, "text/html", html);
    });

    // Google connectivity check - 多種 URL 格式
    server.on("/connectivitycheck.gstatic.com/generate_204", HTTP_GET, []() {
        Serial.println("📱 Google connectivity check detected");
        String html = "<!DOCTYPE html><html><head>";
        html += "<meta http-equiv='refresh' content='0;url=http://192.168.4.1/'>";
        html += "</head><body>Redirecting...</body></html>";
        server.send(200, "text/html", html);
    });

    // Android 7+ 額外檢測端點
    server.on("/mobile/status.php", HTTP_GET, []() {
        Serial.println("📱 Android mobile status check");
        String html = "<!DOCTYPE html><html><head>";
        html += "<meta http-equiv='refresh' content='0;url=http://192.168.4.1/'>";
        html += "</head><body>Redirecting...</body></html>";
        server.send(200, "text/html", html);
    });

    // Microsoft NCSI (Windows)
    server.on("/ncsi.txt", HTTP_GET, []() {
        Serial.println("📱 Windows NCSI detected");
        server.send(200, "text/plain", "Microsoft NCSI");
    });

    // Apple Captive Portal 檢測
    server.on("/hotspot-detect.html", HTTP_GET, []() {
        Serial.println("📱 Apple Captive Portal detected");
        server.sendHeader("Location", "http://192.168.4.1/", true);
        server.send(302, "text/html", "");
    });

    server.on("/library/test/success.html", HTTP_GET, []() {
        Serial.println("📱 Apple connectivity test detected");
        server.sendHeader("Location", "http://192.168.4.1/", true);
        server.send(302, "text/html", "");
    });
    // ==================== End Captive Portal ====================

    // Root path - serve index.html with improved error handling
    server.on("/", HTTP_GET, []() {
        Serial.println("🌐 Root path requested");
        
        File file = SPIFFS.open("/index.html", "r");
        if (file && file.size() > 0) {
            Serial.printf("✅ Serving index.html (%d bytes)\n", file.size());
            server.sendHeader("Content-Type", "text/html");
            // 強制禁用快取
            server.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0");
            server.sendHeader("Pragma", "no-cache");
            server.sendHeader("Expires", "0");
            server.streamFile(file, "text/html");
            file.close();
            return;
        } else {
            Serial.println("❌ index.html not found or empty, serving fallback");
            if (file) file.close();
            
            // Fallback HTML page
            String html = "<!DOCTYPE html><html><head><title>ESP32 Motor Control</title>";
            html += "<style>body{font-family:Arial;margin:40px;} .btn{padding:10px 20px;margin:5px;background:#007cba;color:white;border:none;border-radius:4px;cursor:pointer;}</style>";
            html += "</head><body>";
            html += "<h1>🚀 ESP32 Motor Control System</h1>";
            html += "<p><strong>Status:</strong> Running ✅</p>";
            html += "<p><strong>IP Address:</strong> " + WiFi.localIP().toString() + "</p>";
            html += "<hr><h2>Quick Test Controls:</h2>";
            html += "<button class='btn' onclick=\"fetch('/api/pwm', {method:'POST', headers:{'Content-Type':'application/x-www-form-urlencoded'}, body:'frequency=1000&duty=25'}).then(r=>alert('PWM Set: 1kHz, 25%'))\">Set 1kHz 25%</button>";
            html += "<button class='btn' onclick=\"fetch('/api/pwm', {method:'POST', headers:{'Content-Type':'application/x-www-form-urlencoded'}, body:'frequency=5000&duty=50'}).then(r=>alert('PWM Set: 5kHz, 50%'))\">Set 5kHz 50%</button>";
            html += "<button class='btn' onclick=\"fetch('/api/pwm', {method:'POST', headers:{'Content-Type':'application/x-www-form-urlencoded'}, body:'duty=0'}).then(r=>alert('PWM OFF'))\">PWM OFF</button>";
            html += "<br><button class='btn' onclick=\"fetch('/api/status').then(r=>r.json()).then(d=>alert('Status: '+JSON.stringify(d,null,2)))\">Get Status</button>";
            html += "<button class='btn' onclick=\"fetch('/api/rpm').then(r=>r.json()).then(d=>alert('RPM: '+d.rpm))\">Get RPM</button>";
            html += "<hr><h2>API Endpoints:</h2>";
            html += "<ul><li>GET <code>/api/status</code> - System status</li>";
            html += "<li>POST <code>/api/pwm?frequency=10000&duty=50</code> - Set PWM</li>";
            html += "<li>GET <code>/api/rpm</code> - RPM reading</li></ul>";
            html += "</body></html>";
            server.send(200, "text/html", html);
        }
    });
    
    // API: System Status
    server.on("/api/status", HTTP_GET, []() {
        Serial.println("📊 API request: /api/status");
        server.sendHeader("Access-Control-Allow-Origin", "*");
        server.sendHeader("Content-Type", "application/json");
        String status = getSystemStatus();
        server.send(200, "application/json", status);
    });
    
    // API: Set PWM parameters  
    server.on("/api/pwm", HTTP_POST, []() {
        server.sendHeader("Access-Control-Allow-Origin", "*");
        server.sendHeader("Content-Type", "application/json");
        
        bool updated = false;
        String message = "";
        String errorMessage = "";
        
        if (server.hasArg("frequency")) {
            uint32_t freq = server.arg("frequency").toInt();
            if (freq >= 10 && freq <= 500000) {
                Serial.printf("📊 Setting PWM frequency to: %d Hz\n", freq);
                setPWMFrequency(freq);
                updated = true;
                message += "Frequency: " + String(freq) + "Hz ";
            } else {
                errorMessage += "Invalid frequency range (10-500000Hz). ";
            }
        }
        if (server.hasArg("duty")) {
            float duty = server.arg("duty").toFloat();
            if (duty >= 0.0 && duty <= 100.0) {
                Serial.printf("📊 Setting PWM duty to: %.1f%%\n", duty);
                setPWMDuty(duty);
                updated = true;
                message += "Duty: " + String(duty) + "% ";
            } else {
                errorMessage += "Invalid duty range (0-100%). ";
            }
        }
        
        if (updated && errorMessage.length() == 0) {
            Serial.printf("✅ PWM updated successfully: %s\n", message.c_str());
            server.send(200, "application/json", "{\"success\":true,\"message\":\"" + message + "\"}");
        } else if (errorMessage.length() > 0) {
            Serial.printf("❌ PWM update failed: %s\n", errorMessage.c_str());
            server.send(400, "application/json", "{\"success\":false,\"message\":\"" + errorMessage + "\"}");
        } else {
            Serial.println("❌ PWM update failed: No valid parameters provided");
            server.send(400, "application/json", "{\"success\":false,\"message\":\"No valid parameters provided\"}");
        }
    });
    
    // API: Get RPM
    server.on("/api/rpm", HTTP_GET, []() {
        Serial.println("📊 API request: /api/rpm");
        server.sendHeader("Access-Control-Allow-Origin", "*");
        server.sendHeader("Content-Type", "application/json");

        JsonDocument doc;
        doc["rpm"] = currentRPM;
        doc["realInputFrequency"] = currentInputFrequency;  // Real tachometer input frequency in Hz
        doc["polePairs"] = motorSettings.polePairs;
        doc["frequency"] = motorSettings.frequency;
        doc["duty"] = motorSettings.duty;
        
        // Calculate input frequency from RPM and pole pairs
        // Input frequency = (RPM / 60) * pole pairs
        float inputFrequency = 0.0;
        if (currentRPM > 0) {
            inputFrequency = (currentRPM / 60.0) * (float)motorSettings.polePairs;
        }
        doc["inputFrequency"] = inputFrequency;
        
        String response;
        serializeJson(doc, response);
        server.send(200, "application/json", response);
    });
    
    // API: Save settings
    server.on("/api/save", HTTP_POST, []() {
        server.sendHeader("Access-Control-Allow-Origin", "*");
        server.sendHeader("Content-Type", "application/json");
        
        saveSettings();
        server.send(200, "application/json", "{\"success\":true,\"message\":\"Settings saved to EEPROM\"}");
    });
    
    // API: Load settings
    server.on("/api/load", HTTP_POST, []() {
        server.sendHeader("Access-Control-Allow-Origin", "*");
        server.sendHeader("Content-Type", "application/json");
        
        loadSettings();
        setPWMFrequency(motorSettings.frequency);
        setPWMDuty(motorSettings.duty);
        
        JsonDocument doc;
        doc["success"] = true;
        doc["message"] = "Settings loaded from EEPROM";
        doc["frequency"] = motorSettings.frequency;
        doc["duty"] = motorSettings.duty;
        doc["polePairs"] = motorSettings.polePairs;
        doc["maxFrequency"] = motorSettings.maxFrequency;
        doc["dutyStepSize"] = motorSettings.dutyStepSize;
        doc["freqStepSize"] = motorSettings.freqStepSize;
        
        String response;
        serializeJson(doc, response);
        server.send(200, "application/json", response);
    });
    
    // API: Set Pole Pairs
    server.on("/api/pole-pairs", HTTP_POST, []() {
        server.sendHeader("Access-Control-Allow-Origin", "*");
        server.sendHeader("Content-Type", "application/json");
        
        if (server.hasArg("polePairs")) {
            uint8_t polePairs = server.arg("polePairs").toInt();
            if (polePairs >= 1 && polePairs <= 12) {
                motorSettings.polePairs = polePairs;
                Serial.printf("Pole pairs set to: %d\n", polePairs);
                server.send(200, "application/json", "{\"success\":true,\"message\":\"Pole pairs updated\"}");
            } else {
                server.send(400, "application/json", "{\"success\":false,\"message\":\"Invalid pole pairs range (1-12)\"}");
            }
        } else {
            server.send(400, "application/json", "{\"success\":false,\"message\":\"Missing polePairs parameter\"}");
        }
    });
    
    // API: Set Max Frequency
    server.on("/api/max-frequency", HTTP_POST, []() {
        server.sendHeader("Access-Control-Allow-Origin", "*");
        server.sendHeader("Content-Type", "application/json");

        if (server.hasArg("maxFrequency")) {
            uint32_t maxFreq = server.arg("maxFrequency").toInt();
            if (maxFreq >= 1000 && maxFreq <= 500000) {
                motorSettings.maxFrequency = maxFreq;
                Serial.printf("📊 Max frequency set to: %d Hz\n", maxFreq);
                server.send(200, "application/json", "{\"success\":true,\"message\":\"Max frequency updated\"}");
            } else {
                server.send(400, "application/json", "{\"success\":false,\"message\":\"Invalid max frequency range (1kHz-500kHz)\"}");
            }
        } else {
            server.send(400, "application/json", "{\"success\":false,\"message\":\"Missing maxFrequency parameter\"}");
        }
    });

    // API: Get LED Brightness (GET)
    server.on("/api/led-brightness", HTTP_GET, []() {
        Serial.println("💡 API request: GET /api/led-brightness");
        server.sendHeader("Access-Control-Allow-Origin", "*");
        server.sendHeader("Content-Type", "application/json");

        JsonDocument doc;
        doc["brightness"] = motorSettings.ledBrightness;
        doc["success"] = true;

        String response;
        serializeJson(doc, response);
        server.send(200, "application/json", response);
    });

    // API: Set LED Brightness (POST)
    server.on("/api/led-brightness", HTTP_POST, []() {
        Serial.println("💡 API request: POST /api/led-brightness");
        server.sendHeader("Access-Control-Allow-Origin", "*");
        server.sendHeader("Content-Type", "application/json");

        if (server.hasArg("brightness")) {
            uint8_t brightness = server.arg("brightness").toInt();
            if (brightness >= 0 && brightness <= 255) {
                setLEDBrightness(brightness);
                Serial.printf("✅ LED brightness set to: %d/255\n", brightness);
                server.send(200, "application/json", "{\"success\":true,\"message\":\"LED brightness updated\"}");
            } else {
                server.send(400, "application/json", "{\"success\":false,\"message\":\"Invalid brightness range (0-255)\"}");
            }
        } else {
            server.send(400, "application/json", "{\"success\":false,\"message\":\"Missing brightness parameter\"}");
        }
    });

    // API: LED Brightness OPTIONS (CORS preflight)
    server.on("/api/led-brightness", HTTP_OPTIONS, []() {
        server.sendHeader("Access-Control-Allow-Origin", "*");
        server.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
        server.sendHeader("Access-Control-Allow-Headers", "Content-Type");
        server.send(200);
    });

    // API: Get AP Mode Status (GET)
    server.on("/api/ap-mode", HTTP_GET, []() {
        Serial.println("📡 API request: GET /api/ap-mode");
        server.sendHeader("Access-Control-Allow-Origin", "*");
        server.sendHeader("Content-Type", "application/json");

        JsonDocument doc;
        doc["enabled"] = motorSettings.apModeEnabled;
        doc["active"] = apModeActive;
        if (apModeActive) {
            doc["ip"] = WiFi.softAPIP().toString();
            doc["ssid"] = AP_SSID;
            doc["clients"] = WiFi.softAPgetStationNum();
        }
        doc["success"] = true;

        String response;
        serializeJson(doc, response);
        server.send(200, "application/json", response);
    });

    // API: Control AP Mode (POST)
    server.on("/api/ap-mode", HTTP_POST, []() {
        Serial.println("📡 API request: POST /api/ap-mode");
        server.sendHeader("Access-Control-Allow-Origin", "*");
        server.sendHeader("Content-Type", "application/json");

        if (server.hasArg("enabled")) {
            String enabledArg = server.arg("enabled");
            bool enable = (enabledArg == "true" || enabledArg == "1");

            if (enable) {
                if (!apModeActive) {
                    motorSettings.apModeEnabled = true;
                    setupWiFiAP();
                    Serial.println("✅ AP mode enabled via Web API");
                    server.send(200, "application/json", "{\"success\":true,\"message\":\"AP mode enabled\"}");
                } else {
                    Serial.println("⚠️  AP mode already active");
                    server.send(200, "application/json", "{\"success\":true,\"message\":\"AP mode already active\"}");
                }
            } else {
                if (apModeActive) {
                    motorSettings.apModeEnabled = false;
                    stopWiFiAP();
                    Serial.println("✅ AP mode disabled via Web API");
                    server.send(200, "application/json", "{\"success\":true,\"message\":\"AP mode disabled\"}");
                } else {
                    Serial.println("⚠️  AP mode not active");
                    server.send(200, "application/json", "{\"success\":true,\"message\":\"AP mode not active\"}");
                }
            }
        } else {
            server.send(400, "application/json", "{\"success\":false,\"message\":\"Missing enabled parameter\"}");
        }
    });

    // API: AP Mode OPTIONS (CORS preflight)
    server.on("/api/ap-mode", HTTP_OPTIONS, []() {
        server.sendHeader("Access-Control-Allow-Origin", "*");
        server.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
        server.sendHeader("Access-Control-Allow-Headers", "Content-Type");
        server.send(200);
    });

    // API: Configure custom strings (GET)
    server.on("/api/config", HTTP_GET, []() {
        server.sendHeader("Access-Control-Allow-Origin", "*");
        server.sendHeader("Content-Type", "application/json");

        JsonDocument doc;
        doc["title"] = motorSettings.title;
        doc["subtitle"] = motorSettings.subtitle;
        doc["bleDeviceName"] = motorSettings.bleDeviceName;
        doc["dutyStepSize"] = motorSettings.dutyStepSize;
        doc["freqStepSize"] = motorSettings.freqStepSize;
        doc["language"] = motorSettings.language;
        doc["rpmUpdateRate"] = motorSettings.rpmUpdateRate;
        doc["maxFrequency"] = motorSettings.maxFrequency;
        doc["polePairs"] = motorSettings.polePairs;
        doc["wifiSSID"] = motorSettings.wifiSSID;
        // 不返回實際密碼，但如果已設置則返回占位符
        doc["wifiPassword"] = motorSettings.wifiPassword.length() > 0 ? "********" : "";
        doc["ledBrightness"] = motorSettings.ledBrightness;

        String response;
        serializeJson(doc, response);
        server.send(200, "application/json", response);
    });
    
    // API: Configure custom strings (POST)
    server.on("/api/config", HTTP_POST, []() {
        server.sendHeader("Access-Control-Allow-Origin", "*");
        server.sendHeader("Content-Type", "application/json");
        
        JsonDocument doc;
        deserializeJson(doc, server.arg("plain"));
        
        bool changed = false;
        
        if (doc["title"].is<String>()) {
            String newTitle = doc["title"].as<String>();
            if (newTitle.length() > 0 && newTitle.length() <= 50) {
                motorSettings.title = newTitle;
                changed = true;
            }
        }
        
        if (doc["subtitle"].is<String>()) {
            String newSubtitle = doc["subtitle"].as<String>();
            if (newSubtitle.length() > 0 && newSubtitle.length() <= 50) {
                motorSettings.subtitle = newSubtitle;
                changed = true;
            }
        }
        
        if (doc["bleDeviceName"].is<String>()) {
            String newBleDeviceName = doc["bleDeviceName"].as<String>();
            if (newBleDeviceName.length() > 0 && newBleDeviceName.length() <= 30) {
                motorSettings.bleDeviceName = newBleDeviceName;
                changed = true;
            }
        }
        
        if (doc["dutyStepSize"].is<float>()) {
            float newDutyStep = doc["dutyStepSize"].as<float>();
            if (newDutyStep > 0 && newDutyStep <= 100.0) {
                motorSettings.dutyStepSize = newDutyStep;
                changed = true;
            }
        }
        
        if (doc["freqStepSize"].is<int>()) {
            uint32_t newFreqStep = doc["freqStepSize"].as<int>();
            if (newFreqStep > 0 && newFreqStep <= 100000) {
                motorSettings.freqStepSize = newFreqStep;
                changed = true;
            }
        }
        
        if (doc["language"].is<String>()) {
            String newLanguage = doc["language"].as<String>();
            if (newLanguage == "en" || newLanguage == "zh-CN") {
                motorSettings.language = newLanguage;
                changed = true;

                // Auto-save language setting to EEPROM immediately
                preferences.putString("language", motorSettings.language);
                Serial.printf("💾 Language changed to '%s' and saved to EEPROM\n", motorSettings.language.c_str());
            }
        }

        if (doc["rpmUpdateRate"].is<int>()) {
            uint32_t newRate = doc["rpmUpdateRate"].as<int>();
            if (newRate >= 20 && newRate <= 1000) {
                motorSettings.rpmUpdateRate = newRate;
                changed = true;
            }
        }

        if (doc["maxFrequency"].is<int>()) {
            uint32_t newMaxFreq = doc["maxFrequency"].as<int>();
            if (newMaxFreq >= 1000 && newMaxFreq <= 500000) {
                motorSettings.maxFrequency = newMaxFreq;
                changed = true;
            }
        }

        if (doc["polePairs"].is<int>()) {
            uint8_t newPolePairs = doc["polePairs"].as<int>();
            if (newPolePairs >= 1 && newPolePairs <= 12) {
                motorSettings.polePairs = newPolePairs;
                changed = true;
            }
        }

        if (doc["ledBrightness"].is<int>()) {
            uint8_t newBrightness = doc["ledBrightness"].as<int>();
            if (newBrightness <= 255) {
                motorSettings.ledBrightness = newBrightness;
                setLEDBrightness(newBrightness);
                changed = true;
            }
        }

        if (doc["wifiSSID"].is<String>()) {
            String newSSID = doc["wifiSSID"].as<String>();
            if (newSSID.length() > 0 && newSSID.length() <= 32) {
                motorSettings.wifiSSID = newSSID;
                changed = true;
            }
        }

        if (doc["wifiPassword"].is<String>()) {
            String newPassword = doc["wifiPassword"].as<String>();
            if (newPassword.length() >= 8 && newPassword.length() <= 64) {
                motorSettings.wifiPassword = newPassword;
                changed = true;
            }
        }

        JsonDocument response;
        response["success"] = true;
        response["message"] = changed ? "Configuration updated" : "No valid changes";
        response["title"] = motorSettings.title;
        response["subtitle"] = motorSettings.subtitle;
        response["bleDeviceName"] = motorSettings.bleDeviceName;
        response["dutyStepSize"] = motorSettings.dutyStepSize;
        response["freqStepSize"] = motorSettings.freqStepSize;
        response["language"] = motorSettings.language;
        response["rpmUpdateRate"] = motorSettings.rpmUpdateRate;
        response["maxFrequency"] = motorSettings.maxFrequency;
        response["polePairs"] = motorSettings.polePairs;
        response["ledBrightness"] = motorSettings.ledBrightness;
        response["wifiSSID"] = motorSettings.wifiSSID;

        String responseStr;
        serializeJson(response, responseStr);
        server.send(200, "application/json", responseStr);
    });
    
    // API: Real-time RPM stream (Server-Sent Events)
    server.on("/api/rpm-stream", HTTP_GET, []() {
        server.sendHeader("Access-Control-Allow-Origin", "*");
        server.sendHeader("Content-Type", "text/event-stream");
        server.sendHeader("Cache-Control", "no-cache");
        server.sendHeader("Connection", "keep-alive");
        
        // Send initial data
        String eventData = "data: {\"rpm\":" + String(currentRPM) + 
                          ",\"duty\":" + String(motorSettings.duty) + 
                          ",\"frequency\":" + String(motorSettings.frequency) + 
                          ",\"timestamp\":" + String(millis()) + "}\n\n";
        server.send(200, "text/event-stream", eventData);
    });
    
    // API: Historical RPM data for charting (last N samples)
    server.on("/api/rpm-history", HTTP_GET, []() {
        server.sendHeader("Access-Control-Allow-Origin", "*");
        server.sendHeader("Content-Type", "application/json");
        
        // For now, return current RPM (in real implementation, you'd store history)
        JsonDocument doc;
        doc["current_rpm"] = currentRPM;
        doc["current_duty"] = motorSettings.duty;
        doc["current_frequency"] = motorSettings.frequency;
        doc["timestamp"] = millis();
        
        String response;
        serializeJson(doc, response);
        server.send(200, "application/json", response);
    });
    
    // Handle preflight CORS requests
    server.on("/api/pwm", HTTP_OPTIONS, []() {
        server.sendHeader("Access-Control-Allow-Origin", "*");
        server.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
        server.sendHeader("Access-Control-Allow-Headers", "Content-Type");
        server.send(200);
    });
    
    server.on("/api/config", HTTP_OPTIONS, []() {
        server.sendHeader("Access-Control-Allow-Origin", "*");
        server.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
        server.sendHeader("Access-Control-Allow-Headers", "Content-Type");
        server.send(200);
    });
    
    server.on("/api/max-frequency", HTTP_OPTIONS, []() {
        server.sendHeader("Access-Control-Allow-Origin", "*");
        server.sendHeader("Access-Control-Allow-Methods", "POST, OPTIONS");
        server.sendHeader("Access-Control-Allow-Headers", "Content-Type");
        server.send(200);
    });
    
    // Static file handler - serve any file from SPIFFS
    server.onNotFound([]() {
        String path = server.uri();
        Serial.printf("🔍 Requested path: %s\n", path.c_str());
        
        // Try to serve the file from SPIFFS
        if (SPIFFS.exists(path)) {
            File file = SPIFFS.open(path, "r");
            if (file && file.size() > 0) {
                String contentType = "text/plain";
                if (path.endsWith(".html")) contentType = "text/html";
                else if (path.endsWith(".css")) contentType = "text/css";
                else if (path.endsWith(".js")) contentType = "application/javascript";
                else if (path.endsWith(".json")) contentType = "application/json";
                
                Serial.printf("✅ Serving %s (%d bytes) as %s\n", path.c_str(), file.size(), contentType.c_str());
                server.streamFile(file, contentType);
                file.close();
                return;
            }
            if (file) file.close();
        }
        
        // File not found - 404 response
        String message = "File Not Found\n\n";
        message += "URI: " + server.uri() + "\n";
        message += "Method: ";
        message += (server.method() == HTTP_GET) ? "GET" : "POST";
        message += "\n";
        message += "Arguments: " + String(server.args()) + "\n";
        for (uint8_t i = 0; i < server.args(); i++) {
            message += " " + server.argName(i) + ": " + server.arg(i) + "\n";
        }
        Serial.printf("❌ File not found: %s\n", server.uri().c_str());
        server.send(404, "text/plain", message);
    });
    
    server.begin();
    Serial.println("✅ Web server started");
    webServerStarted = true;
}

void setPWMFrequency(uint32_t frequency) {
    if (frequency < 10) frequency = 10;
    if (frequency > 500000) frequency = 500000;

    // 檢查MCPWM是否已初始化
    if (!mcpwmInitialized) {
        Serial.println("❌ MCPWM not initialized!");
        return;
    }

    // 🔑 關鍵優化:如果頻率沒有改變,直接返回
    uint32_t oldFrequency = motorSettings.frequency;
    if (frequency == oldFrequency) {
        Serial.printf("⏭️  PWM frequency unchanged (%d Hz), skipping update\n", frequency);
        return;
    }

    motorSettings.frequency = frequency;
    float currentDutyPercent = motorSettings.duty;

    // 🔑 使用MCPWM動態改變頻率 - 這是關鍵!不需要重新初始化
    esp_err_t result = mcpwm_set_frequency(PWM_MCPWM_UNIT, PWM_MCPWM_TIMER, frequency);

    if (result == ESP_OK) {
        Serial.printf("✅ PWM frequency set to: %d Hz (duty: %.1f%%, using MCPWM)\n",
                      frequency, currentDutyPercent);

        // 發送脈衝信號通知頻率已改變
        sendPulseOutput();
    } else {
        Serial.printf("❌ Failed to set PWM frequency: %s\n", esp_err_to_name(result));
    }
}

void setPWMDuty(float duty) {
    // 限制 duty cycle 範圍
    if (duty < 0.0) duty = 0.0;
    if (duty > 100.0) duty = 100.0;

    // 檢查MCPWM是否已初始化
    if (!mcpwmInitialized) {
        Serial.println("❌ MCPWM not initialized!");
        return;
    }

    // 🔑 關鍵優化:如果 duty 沒有改變,直接返回
    float oldDuty = motorSettings.duty;
    if (duty == oldDuty) {
        Serial.printf("⏭️  PWM duty unchanged (%.1f%%), skipping update\n", duty);
        return;
    }

    motorSettings.duty = duty;

    // 🔑 使用MCPWM動態改變duty - 無需重新初始化
    esp_err_t result = mcpwm_set_duty(PWM_MCPWM_UNIT, PWM_MCPWM_TIMER, MCPWM_OPR_A, duty);

    if (result == ESP_OK) {
        // 立即應用duty變更(MCPWM會在下一個週期邊界應用)
        mcpwm_set_duty_type(PWM_MCPWM_UNIT, PWM_MCPWM_TIMER, MCPWM_OPR_A, MCPWM_DUTY_MODE_0);

        lastDutyState = duty;

        Serial.printf("✅ PWM duty set to: %.1f%% (using MCPWM)\n", duty);

        // 發送脈衝信號通知占空比已改變
        sendPulseOutput();
    } else {
        Serial.printf("❌ Failed to set PWM duty: %s\n", esp_err_to_name(result));
    }
}

void updateRPM() {
    static unsigned long lastDebugTime = 0;
    static unsigned long lastCaptureProcessTime = 0;
    static float lastValidRPM = 0.0;

    // Check if we have new capture data
    if (newCaptureAvailable) {
        newCaptureAvailable = false;

        // MCPWM Capture Timer 頻率 (APB clock, typically 80 MHz for ESP32-S3)
        const uint32_t TIMER_FREQ = MCPWM_CAP_TIMER_CLK;  // 80 MHz

        if (capturePeriod > 0) {
            // 從週期計算頻率: frequency = timer_freq / period_ticks
            float measuredFrequency = (float)TIMER_FREQ / (float)capturePeriod;

            // Apply calibration factor to correct for any timing offsets
            // This can be adjusted based on testing with known frequencies
            float calibrationFactor = 1.0; // Start with no calibration, adjust if needed
            float calibratedFrequency = measuredFrequency * calibrationFactor;

            // Store the real input frequency from tachometer
            currentInputFrequency = calibratedFrequency;

            // Calculate RPM: frequency (Hz) * 60 (seconds/minute) / pole pairs
            // For electrical frequency to mechanical RPM conversion
            currentRPM = (calibratedFrequency * 60.0) / (float)motorSettings.polePairs;

            if (currentRPM < 0) currentRPM = 0;

            // Sanity check: reject obviously wrong readings (> 1,000,000 RPM)
            // 注意：對於高頻測試（如 10kHz），RPM 可能達到 300,000
            if (currentRPM > 1000000.0) {
                currentRPM = lastValidRPM; // Keep last valid reading
            } else {
                lastValidRPM = currentRPM; // Update last valid reading
            }

            lastCaptureProcessTime = millis();

            // Debug output every 5 seconds when capture data is available
            if (millis() - lastDebugTime > 5000) {
                Serial.printf("🔍 RPM Debug (MCPWM): period=%u ticks, freq=%.1f Hz, cal_freq=%.1f Hz, RPM=%.1f\n",
                             capturePeriod, measuredFrequency, calibratedFrequency, currentRPM);
                lastDebugTime = millis();
            }
        }
    } else {
        // No new capture data available
        // If it's been too long since last capture (>1 second), assume motor stopped
        if (millis() - lastCaptureProcessTime > 1000) {
            currentRPM = 0.0;
            currentInputFrequency = 0.0;  // No real tachometer signal

            if (millis() - lastDebugTime > 10000) {
                Serial.printf("⚠️  No tachometer signal detected - RPM set to 0\n");
                lastDebugTime = millis();
            }
        }
    }
}

void saveSettings() {
    preferences.putUInt("frequency", motorSettings.frequency);
    preferences.putFloat("duty", motorSettings.duty);
    preferences.putUChar("polePairs", motorSettings.polePairs);
    preferences.putUInt("maxFreq", motorSettings.maxFrequency);
    preferences.putString("title", motorSettings.title);
    preferences.putString("subtitle", motorSettings.subtitle);
    preferences.putString("bleDeviceName", motorSettings.bleDeviceName);
    preferences.putFloat("dutyStep", motorSettings.dutyStepSize);
    preferences.putUInt("freqStep", motorSettings.freqStepSize);
    preferences.putString("language", motorSettings.language);
    preferences.putUChar("ledBright", motorSettings.ledBrightness);
    preferences.putString("wifiSSID", motorSettings.wifiSSID);
    preferences.putString("wifiPass", motorSettings.wifiPassword);
    preferences.putUInt("rpmUpdate", motorSettings.rpmUpdateRate);
    preferences.putBool("apModeEn", motorSettings.apModeEnabled);

    Serial.println("✅ Settings saved to EEPROM");

    // 顯示 WiFi 設定保存狀態
    if (motorSettings.wifiSSID.length() > 0) {
        Serial.printf("   📡 WiFi SSID saved: %s\n", motorSettings.wifiSSID.c_str());
        Serial.printf("   📡 WiFi Password saved: %s (%d characters)\n",
                     motorSettings.wifiPassword.length() > 0 ? "✅ Yes" : "❌ NO (empty)",
                     motorSettings.wifiPassword.length());
    }
}

void loadSettings() {
    motorSettings.frequency = preferences.getUInt("frequency", DEFAULT_FREQUENCY);
    motorSettings.duty = preferences.getFloat("duty", DEFAULT_DUTY);
    motorSettings.polePairs = preferences.getUChar("polePairs", DEFAULT_POLE_PAIRS);
    motorSettings.maxFrequency = preferences.getUInt("maxFreq", DEFAULT_MAX_FREQ);
    motorSettings.title = preferences.getString("title", "GMT Motor Control");
    motorSettings.subtitle = preferences.getString("subtitle", "PWM Control & RPM Monitor");
    motorSettings.bleDeviceName = preferences.getString("bleDeviceName", "GMT_Motor_BLE");
    motorSettings.dutyStepSize = preferences.getFloat("dutyStep", 1.0);
    motorSettings.freqStepSize = preferences.getUInt("freqStep", 10);
    motorSettings.language = preferences.getString("language", "zh-CN");  // Default to Chinese
    motorSettings.ledBrightness = preferences.getUChar("ledBright", DEFAULT_LED_BRIGHTNESS);
    motorSettings.wifiSSID = preferences.getString("wifiSSID", "");
    motorSettings.wifiPassword = preferences.getString("wifiPass", "");
    motorSettings.rpmUpdateRate = preferences.getUInt("rpmUpdate", DEFAULT_RPM_UPDATE_RATE);
    motorSettings.apModeEnabled = preferences.getBool("apModeEn", DEFAULT_AP_MODE_ENABLED);

    Serial.printf("✅ Settings loaded: Freq=%d, Duty=%.1f, Poles=%d, Language=%s, LED Brightness=%d, RPM Update=%dms, AP Mode=%s\n",
                  motorSettings.frequency, motorSettings.duty, motorSettings.polePairs,
                  motorSettings.language.c_str(), motorSettings.ledBrightness, motorSettings.rpmUpdateRate,
                  motorSettings.apModeEnabled ? "Enabled" : "Disabled");

    // 顯示 WiFi 設定狀態（不顯示實際密碼，只顯示長度）
    if (motorSettings.wifiSSID.length() > 0) {
        Serial.printf("📡 Saved WiFi SSID: %s\n", motorSettings.wifiSSID.c_str());
        Serial.printf("📡 Saved WiFi Password: %s (%d characters)\n",
                     motorSettings.wifiPassword.length() > 0 ? "✅ Set" : "❌ NOT SET",
                     motorSettings.wifiPassword.length());
    } else {
        Serial.println("📡 No WiFi credentials saved");
    }
}

String getSystemUptime() {
    uint32_t uptime = (millis() - systemStartTime) / 1000;
    uint32_t hours = uptime / 3600;
    uint32_t minutes = (uptime % 3600) / 60;
    uint32_t seconds = uptime % 60;
    
    return String(hours) + ":" + 
           (minutes < 10 ? "0" : "") + String(minutes) + ":" +
           (seconds < 10 ? "0" : "") + String(seconds);
}

String getSystemStatus() {
    JsonDocument doc;

    doc["frequency"] = motorSettings.frequency;
    doc["duty"] = motorSettings.duty;
    doc["polePairs"] = motorSettings.polePairs;
    doc["maxFrequency"] = motorSettings.maxFrequency;
    doc["rpm"] = currentRPM;
    doc["realInputFrequency"] = currentInputFrequency;  // Real tachometer input frequency in Hz
    doc["uptime"] = getSystemUptime();
    doc["wifiConnected"] = (WiFi.status() == WL_CONNECTED);  // 直接檢查實際 WiFi 狀態
    doc["wifiIP"] = WiFi.localIP().toString();
    doc["bleConnected"] = bleProvisioning.isDeviceConnected();
    doc["freeHeap"] = ESP.getFreeHeap();
    doc["title"] = motorSettings.title;
    doc["subtitle"] = motorSettings.subtitle;
    doc["bleDeviceName"] = motorSettings.bleDeviceName;
    doc["firmwareVersion"] = FIRMWARE_VERSION;  // Add firmware version
    doc["ledBrightness"] = motorSettings.ledBrightness;  // Add LED brightness
    doc["rpmUpdateRate"] = motorSettings.rpmUpdateRate;  // RPM 圖表更新率
    doc["apModeEnabled"] = motorSettings.apModeEnabled;  // AP 模式設定
    doc["apModeActive"] = apModeActive;  // AP 模式運作狀態
    doc["apIP"] = apModeActive ? WiFi.softAPIP().toString() : "";  // AP IP 位址

    String output;
    serializeJson(doc, output);
    return output;
}

// ==================== CDC Console 命令處理函式 ====================

// 顯示幫助訊息
void printConsoleHelp() {
    Serial.println("\n╔══════════════════════════════════════════════════════════════╗");
    Serial.println("║         ESP32-S3 Motor Control - Console Commands           ║");
    Serial.println("╚══════════════════════════════════════════════════════════════╝");
    Serial.println("");
    Serial.println("📋 Available Commands:");
    Serial.println("  help                           - 顯示此幫助訊息");
    Serial.println("  status | show                  - 顯示系統狀態和所有設定");
    Serial.println("");
    Serial.println("⚙️  Set Commands:");
    Serial.println("  set pwm_freq <Hz>              - 設定 PWM 頻率 (10-500000)");
    Serial.println("  set pwm_duty <%>               - 設定 PWM 占空比 (0-100)");
    Serial.println("  set led_brightness <0-255>     - 設定 LED 亮度");
    Serial.println("  set pole_pairs <1-12>          - 設定極對數");
    Serial.println("  set max_freq <Hz>              - 設定最大頻率");
    Serial.println("  set wifi_ssid <ssid>           - 設定 WiFi SSID");
    Serial.println("  set wifi_password <password>   - 設定 WiFi 密碼");
    Serial.println("");
    Serial.println("💾 Settings Management:");
    Serial.println("  save                           - 儲存設定到 EEPROM");
    Serial.println("  load                           - 從 EEPROM 載入設定");
    Serial.println("  reset                          - 重置所有設定為預設值");
    Serial.println("");
    Serial.println("🌐 Network:");
    Serial.println("  wifi <ssid> <password>         - 設定 WiFi 並立即連線");
    Serial.println("  wifi connect                   - 使用保存的認證連接 WiFi");
    Serial.println("  ip                             - 顯示當前 IP 地址");
    Serial.println("  start_web                      - 啟動 Web 伺服器");
    Serial.println("  ap on                          - 啟動 AP 模式（熱點）");
    Serial.println("  ap off                         - 關閉 AP 模式");
    Serial.println("  ap status                      - 顯示 AP 模式狀態");
    Serial.println("");
    Serial.println("══════════════════════════════════════════════════════════════\n");
}

// 顯示系統設定
void printSystemSettings() {
    Serial.println("\n╔══════════════════════════════════════════════════════════════╗");
    Serial.println("║                    System Settings                           ║");
    Serial.println("╚══════════════════════════════════════════════════════════════╝");
    Serial.println("");

    // PWM Settings
    Serial.println("📊 PWM Settings:");
    Serial.printf("  Frequency:        %10d Hz\n", motorSettings.frequency);
    Serial.printf("  Duty Cycle:       %10.1f %%\n", motorSettings.duty);
    Serial.println("");

    // RPM Settings
    Serial.println("🔄 RPM Measurement:");
    Serial.printf("  Current RPM:      %10.0f\n", currentRPM);
    Serial.printf("  Input Frequency:  %10.2f Hz\n", currentInputFrequency);
    Serial.printf("  Pole Pairs:       %10d\n", motorSettings.polePairs);
    Serial.printf("  Max Frequency:    %10d Hz\n", motorSettings.maxFrequency);
    Serial.println("");

    // LED Settings
    Serial.println("💡 LED Settings:");
    Serial.printf("  Brightness:       %10d / 255\n", motorSettings.ledBrightness);
    Serial.println("");

    // Network Status
    Serial.println("🌐 Network Status:");
    Serial.printf("  WiFi Connected:   %10s\n", (WiFi.status() == WL_CONNECTED) ? "Yes" : "No");
    if (WiFi.status() == WL_CONNECTED) {
        Serial.printf("  STA IP Address:   %s\n", WiFi.localIP().toString().c_str());
    }
    Serial.printf("  Saved WiFi SSID:  %s\n", motorSettings.wifiSSID.length() > 0 ? motorSettings.wifiSSID.c_str() : "(not set)");
    Serial.printf("  WiFi Password:    %s\n", motorSettings.wifiPassword.length() > 0 ? "********" : "(not set)");
    Serial.printf("  BLE Connected:    %10s\n", bleProvisioning.isDeviceConnected() ? "Yes" : "No");
    Serial.printf("  AP Mode Enabled:  %10s\n", motorSettings.apModeEnabled ? "Yes" : "No");
    Serial.printf("  AP Mode Active:   %10s\n", apModeActive ? "Yes" : "No");
    if (apModeActive) {
        Serial.printf("  AP IP Address:    %s\n", WiFi.softAPIP().toString().c_str());
        Serial.printf("  AP SSID:          %s\n", AP_SSID);
        Serial.printf("  AP Clients:       %10d\n", WiFi.softAPgetStationNum());
    }
    Serial.println("");

    // UI Settings
    Serial.println("🎨 UI Configuration:");
    Serial.printf("  Title:            %s\n", motorSettings.title.c_str());
    Serial.printf("  Subtitle:         %s\n", motorSettings.subtitle.c_str());
    Serial.printf("  BLE Device Name:  %s\n", motorSettings.bleDeviceName.c_str());
    Serial.printf("  Language:         %s\n", motorSettings.language.c_str());
    Serial.println("");

    // System Info
    Serial.println("💻 System Information:");
    Serial.printf("  Firmware Version: %s\n", FIRMWARE_VERSION);
    Serial.printf("  Uptime:           %s\n", getSystemUptime().c_str());
    Serial.printf("  Free Heap:        %d bytes\n", ESP.getFreeHeap());
    Serial.println("");
    Serial.println("══════════════════════════════════════════════════════════════\n");
}

// 處理主控台命令
void processConsoleCommand(String command) {
    command.trim();
    command.toLowerCase();

    if (command.length() == 0) {
        return;  // 忽略空命令
    }

    Serial.println(""); // 空行以便於閱讀

    // Help command
    if (command == "help") {
        printConsoleHelp();
        return;
    }

    // Status / Show command
    if (command == "status" || command == "show") {
        printSystemSettings();
        return;
    }

    // Save command
    if (command == "save") {
        saveSettings();
        Serial.println("✅ Settings saved to EEPROM successfully!");
        return;
    }

    // Load command
    if (command == "load") {
        loadSettings();
        setPWMFrequency(motorSettings.frequency);
        setPWMDuty(motorSettings.duty);
        setLEDBrightness(motorSettings.ledBrightness);
        Serial.println("✅ Settings loaded from EEPROM successfully!");
        return;
    }

    // Reset command
    if (command == "reset") {
        Serial.println("⚠️  Resetting all settings to default values...");
        motorSettings.frequency = DEFAULT_FREQUENCY;
        motorSettings.duty = DEFAULT_DUTY;
        motorSettings.polePairs = DEFAULT_POLE_PAIRS;
        motorSettings.maxFrequency = DEFAULT_MAX_FREQ;
        motorSettings.ledBrightness = DEFAULT_LED_BRIGHTNESS;
        motorSettings.title = "GMT Motor Control";
        motorSettings.subtitle = "PWM Control & RPM Monitor";
        motorSettings.bleDeviceName = "GMT_Motor_BLE";
        motorSettings.dutyStepSize = 1.0;
        motorSettings.freqStepSize = 10;
        motorSettings.language = "zh-CN";

        setPWMFrequency(motorSettings.frequency);
        setPWMDuty(motorSettings.duty);
        setLEDBrightness(motorSettings.ledBrightness);

        Serial.println("✅ All settings reset to defaults!");
        Serial.println("💡 Use 'save' command to persist these defaults to EEPROM");
        return;
    }

    // Set commands
    if (command.startsWith("set ")) {
        String params = command.substring(4);
        params.trim();

        int spaceIndex = params.indexOf(' ');
        if (spaceIndex > 0) {
            String parameter = params.substring(0, spaceIndex);
            String value = params.substring(spaceIndex + 1);
            value.trim();

            // Set PWM Frequency
            if (parameter == "pwm_freq") {
                uint32_t freq = value.toInt();
                if (freq >= 10 && freq <= 500000) {
                    setPWMFrequency(freq);
                    Serial.printf("✅ PWM frequency set to: %d Hz\n", freq);
                } else {
                    Serial.println("❌ Error: Frequency must be between 10 and 500000 Hz");
                }
                return;
            }

            // Set PWM Duty
            if (parameter == "pwm_duty") {
                float duty = value.toFloat();
                if (duty >= 0.0 && duty <= 100.0) {
                    setPWMDuty(duty);
                    Serial.printf("✅ PWM duty cycle set to: %.1f%%\n", duty);
                } else {
                    Serial.println("❌ Error: Duty cycle must be between 0 and 100%%");
                }
                return;
            }

            // Set LED Brightness
            if (parameter == "led_brightness") {
                int brightness = value.toInt();
                if (brightness >= 0 && brightness <= 255) {
                    setLEDBrightness((uint8_t)brightness);
                    Serial.printf("✅ LED brightness set to: %d/255\n", brightness);
                } else {
                    Serial.println("❌ Error: Brightness must be between 0 and 255");
                }
                return;
            }

            // Set Pole Pairs
            if (parameter == "pole_pairs") {
                int polePairs = value.toInt();
                if (polePairs >= 1 && polePairs <= 12) {
                    motorSettings.polePairs = (uint8_t)polePairs;
                    Serial.printf("✅ Pole pairs set to: %d\n", polePairs);
                } else {
                    Serial.println("❌ Error: Pole pairs must be between 1 and 12");
                }
                return;
            }

            // Set Max Frequency
            if (parameter == "max_freq") {
                uint32_t maxFreq = value.toInt();
                if (maxFreq >= 1000 && maxFreq <= 500000) {
                    motorSettings.maxFrequency = maxFreq;
                    Serial.printf("✅ Max frequency set to: %d Hz\n", maxFreq);
                } else {
                    Serial.println("❌ Error: Max frequency must be between 1000 and 500000 Hz");
                }
                return;
            }

            // Set WiFi SSID
            if (parameter == "wifi_ssid") {
                motorSettings.wifiSSID = value;
                Serial.printf("✅ WiFi SSID set to: %s\n", value.c_str());
                Serial.println("💡 Use 'set wifi_password' to set the password, then 'save' to persist");
                return;
            }

            // Set WiFi Password
            if (parameter == "wifi_password") {
                motorSettings.wifiPassword = value;
                Serial.printf("✅ WiFi password set successfully (%d characters)\n", value.length());
                Serial.printf("   Current SSID: %s\n", motorSettings.wifiSSID.length() > 0 ? motorSettings.wifiSSID.c_str() : "(not set)");
                Serial.println("💡 Use 'save' to persist, then 'wifi connect' to connect");
                return;
            }

            Serial.printf("❌ Error: Unknown parameter '%s'\n", parameter.c_str());
            Serial.println("💡 Use 'help' to see available parameters");
            return;
        } else {
            Serial.println("❌ Error: Invalid 'set' command format");
            Serial.println("💡 Usage: set <parameter> <value>");
            return;
        }
    }

    // WiFi command
    if (command.startsWith("wifi ")) {
        String params = command.substring(5);
        params.trim();

        // Check for "wifi connect" subcommand
        if (params == "connect") {
            if (motorSettings.wifiSSID.length() == 0) {
                Serial.println("❌ Error: No WiFi SSID saved");
                Serial.println("💡 Use 'set wifi_ssid <ssid>' and 'set wifi_password <password>' first");
                return;
            }

            Serial.printf("🌐 Connecting to saved WiFi: %s\n", motorSettings.wifiSSID.c_str());
            currentSystemState = SYSTEM_WIFI_CONNECTING;
            connectToWiFi(motorSettings.wifiSSID, motorSettings.wifiPassword);
            return;
        }

        // Legacy format: wifi <ssid> <password>
        int spaceIndex = params.indexOf(' ');
        if (spaceIndex > 0) {
            String ssid = params.substring(0, spaceIndex);
            String password = params.substring(spaceIndex + 1);

            Serial.printf("🌐 Connecting to WiFi: %s\n", ssid.c_str());
            currentSystemState = SYSTEM_WIFI_CONNECTING;
            connectToWiFi(ssid, password);
            return;
        } else {
            Serial.println("❌ Error: Invalid WiFi command format");
            Serial.println("💡 Usage: wifi <ssid> <password> OR wifi connect");
            return;
        }
    }

    // IP command - show current IP address
    if (command == "ip") {
        if (WiFi.status() == WL_CONNECTED) {
            Serial.printf("📡 IP Address: %s\n", WiFi.localIP().toString().c_str());
            Serial.printf("📡 Gateway:    %s\n", WiFi.gatewayIP().toString().c_str());
            Serial.printf("📡 Subnet:     %s\n", WiFi.subnetMask().toString().c_str());
            Serial.printf("📡 DNS:        %s\n", WiFi.dnsIP().toString().c_str());
        } else {
            Serial.println("❌ WiFi not connected");
            Serial.println("💡 Use 'wifi connect' or 'wifi <ssid> <password>' to connect");
        }
        return;
    }

    // Start web server command
    if (command == "start_web") {
        manualStartWebServer();
        return;
    }

    // AP commands
    if (command.startsWith("ap ")) {
        String params = command.substring(3);
        params.trim();

        if (params == "on") {
            if (apModeActive) {
                Serial.println("⚠️  AP mode is already active");
                return;
            }
            motorSettings.apModeEnabled = true;
            setupWiFiAP();
            Serial.println("💡 Use 'save' to persist AP mode setting");
            return;
        }

        if (params == "off") {
            if (!apModeActive) {
                Serial.println("⚠️  AP mode is not active");
                return;
            }
            motorSettings.apModeEnabled = false;
            stopWiFiAP();
            Serial.println("✅ AP mode disabled");
            Serial.println("💡 Use 'save' to persist AP mode setting");
            return;
        }

        if (params == "status") {
            Serial.println("📡 AP Mode Status:");
            Serial.printf("  Enabled in settings: %s\n", motorSettings.apModeEnabled ? "Yes" : "No");
            Serial.printf("  Currently active:    %s\n", apModeActive ? "Yes" : "No");
            if (apModeActive) {
                Serial.printf("  SSID:                %s\n", AP_SSID);
                Serial.printf("  Password:            %s\n", AP_PASSWORD);
                Serial.printf("  IP Address:          %s\n", WiFi.softAPIP().toString().c_str());
                Serial.printf("  Connected clients:   %d\n", WiFi.softAPgetStationNum());
            }
            return;
        }

        Serial.println("❌ Error: Invalid AP command");
        Serial.println("💡 Usage: ap on | ap off | ap status");
        return;
    }

    // Unknown command
    Serial.printf("❌ Unknown command: '%s'\n", command.c_str());
    Serial.println("💡 Type 'help' to see available commands");
}