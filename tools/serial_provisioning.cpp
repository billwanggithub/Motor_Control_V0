/*
 * Add this code to your main.cpp setup() function for serial provisioning
 * This is useful for testing without BLE apps
 */

void setupSerialProvisioning() {
    Serial.println("=== WiFi Provisioning Options ===");
    Serial.println("1. Use BLE (default)");
    Serial.println("2. Use Serial Monitor");
    Serial.println("Enter '2' within 10 seconds for serial setup...");
    
    unsigned long startTime = millis();
    while (millis() - startTime < 10000) {
        if (Serial.available()) {
            String input = Serial.readString();
            input.trim();
            
            if (input == "2") {
                serialWiFiSetup();
                return;
            }
        }
        delay(100);
    }
    
    Serial.println("Using BLE provisioning...");
}

void serialWiFiSetup() {
    Serial.println("\n=== Serial WiFi Setup ===");
    
    // Get SSID
    Serial.print("Enter WiFi SSID: ");
    while (!Serial.available()) delay(100);
    receivedSSID = Serial.readString();
    receivedSSID.trim();
    Serial.println(receivedSSID);
    
    // Get Password
    Serial.print("Enter WiFi Password: ");
    while (!Serial.available()) delay(100);
    receivedPassword = Serial.readString();
    receivedPassword.trim();
    Serial.println("Password received");
    
    // Attempt connection
    setupWiFi();
}

/*
 * Add this to the beginning of your setup() function:
 * 
 * Serial.begin(115200);
 * Serial.println("ESP32 Motor Control Starting...");
 * 
 * // Optional: Serial provisioning for testing
 * // setupSerialProvisioning();
 * 
 * // Continue with normal setup...
 */