/*
 * Temporary Serial WiFi Setup
 * Add this to your main.cpp for testing without BLE
 */

// Add this function after the other functions in main.cpp
void serialWiFiSetup() {
    Serial.println("\n=== Serial WiFi Setup ===");
    Serial.println("Enter WiFi credentials via Serial Monitor");
    
    // Get SSID
    Serial.print("Enter WiFi SSID and press Enter: ");
    while (!Serial.available()) {
        delay(100);
    }
    receivedSSID = Serial.readStringUntil('\n');
    receivedSSID.trim();
    Serial.println("SSID: " + receivedSSID);
    
    // Get Password
    Serial.print("Enter WiFi Password and press Enter: ");
    while (!Serial.available()) {
        delay(100);
    }
    receivedPassword = Serial.readStringUntil('\n');
    receivedPassword.trim();
    Serial.println("Password received");
    
    // Attempt connection
    setupWiFi();
}

/*
 * To use this:
 * 1. Add this function to your main.cpp
 * 2. In setup(), replace setupBLE(); with serialWiFiSetup();
 * 3. Upload and use Serial Monitor to enter credentials
 */