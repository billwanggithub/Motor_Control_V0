#ifndef MOTOR_CONTROL_H
#define MOTOR_CONTROL_H

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include <driver/pcnt.h>
#include <driver/ledc.h>
#include <SPIFFS.h>

// Pin definitions for ESP32-S3-DevKitC-1
#define PWM_OUTPUT_PIN      10    // PWM output to motor driver
#define RPM_INPUT_PIN       11    // Tachometer input from motor
#define STATUS_LED_PIN      48    // Built-in RGB LED (WS2812) on ESP32-S3-DevKitC-1

// PWM Configuration
#define PWM_CHANNEL         LEDC_CHANNEL_0
#define PWM_TIMER           LEDC_TIMER_0
#define PWM_MODE            LEDC_LOW_SPEED_MODE
#define PWM_RESOLUTION      LEDC_TIMER_10_BIT
#define PWM_MAX_DUTY        1023  // 2^10 - 1

// RPM Measurement Configuration
#define PCNT_UNIT           PCNT_UNIT_0
#define PCNT_COUNT_CHANNEL  PCNT_CHANNEL_0
#define RPM_UPDATE_INTERVAL 100   // milliseconds

// Default Settings
#define DEFAULT_FREQUENCY   10000 // Hz
#define DEFAULT_DUTY        0     // %
#define DEFAULT_POLE_PAIRS  1
#define DEFAULT_MAX_FREQ    100000 // Hz

// Structure for motor settings
struct MotorSettings {
    uint32_t frequency;
    float duty;
    uint8_t polePairs;
    uint32_t maxFrequency;
    String title;
    String subtitle;
};

// Global variables
extern MotorSettings motorSettings;
extern WebServer server;
extern Preferences preferences;
extern volatile int16_t pulseCount;
extern volatile uint32_t lastPulseTime;
extern volatile uint32_t pulseInterval;
extern float currentRPM;
extern uint32_t systemStartTime;
extern bool wifiConnected;

// Function declarations
void setupPWM();
void setupRPMCounter();
void setupDirectWiFi();
void setupWebServer();
void setupPreferences();

void setPWMFrequency(uint32_t frequency);
void setPWMDuty(float duty);
void updateRPM();
void saveSettings();
void loadSettings();

void handleGetStatus(WebServer &server);
void handleSetPWM(WebServer &server);
void handleGetRPM(WebServer &server);
void handleSaveSettings(WebServer &server);
void handleLoadSettings(WebServer &server);
void handleSetConfig(WebServer &server);
void handleGetConfig(WebServer &server);

String getSystemUptime();
String getSystemStatus();

#endif