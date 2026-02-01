#include "Balboa_WiFiProvisioning.h"

BalboaWiFiProvisioning::BalboaWiFiProvisioning() 
    : provisioningActive(false), connectedToWiFi(false), provisionStartTime(0) {
    
    // Configure WiFiManager
    wifiManager.setConnectTimeout(20);
    wifiManager.setConfigPortalTimeout(AP_TIMEOUT_MS / 1000);
    
    // Set custom AP name
    wifiManager.setAPStaticIPConfig(IPAddress(192, 168, 4, 1), 
                                     IPAddress(192, 168, 4, 1), 
                                     IPAddress(255, 255, 255, 0));
}

void BalboaWiFiProvisioning::begin() {
    Serial.println("\n[WiFiProvisioning] Starting WiFi provisioning system...");
    
    // Check if we have stored credentials
    if (WiFi.SSID() != "") {
        // Try non-blocking connection first
        Serial.println("[WiFiProvisioning] Connecting to stored WiFi: " + WiFi.SSID());
        WiFi.mode(WIFI_STA);
        WiFi.begin();
        
        // Give it 10 seconds to connect
        int attempts = 0;
        while (WiFi.status() != WL_CONNECTED && attempts < 20) {
            delay(500);
            attempts++;
        }
        
        if (WiFi.status() == WL_CONNECTED) {
            connectedToWiFi = true;
            Serial.println("[WiFiProvisioning] ✓ Connected to WiFi!");
            Serial.println("[WiFiProvisioning] SSID: " + WiFi.SSID());
            Serial.println("[WiFiProvisioning] IP: " + WiFi.localIP().toString());
            Serial.println("[WiFiProvisioning] Signal: " + String(getSignalStrength()) + " dBm");
            return;
        }
    }
    
    // No stored credentials or connection failed - start provisioning
    Serial.println("[WiFiProvisioning] No WiFi connection, starting setup portal...");
    Serial.println("[WiFiProvisioning] Connect to AP: Balboa-Setup");
    Serial.println("[WiFiProvisioning] Open http://192.168.4.1 in your browser");
    
    provisioningActive = true;
    provisionStartTime = millis();
    
    // Start WiFiManager in non-blocking mode
    wifiManager.autoConnect("Balboa-Setup");
}

void BalboaWiFiProvisioning::loop() {
    if (!provisioningActive) {
        // Monitor WiFi connection status
        if (WiFi.status() == WL_CONNECTED) {
            if (!connectedToWiFi) {
                connectedToWiFi = true;
                Serial.println("[WiFiProvisioning] ✓ WiFi reconnected!");
                Serial.println("[WiFiProvisioning] IP: " + WiFi.localIP().toString());
                Serial.println("[WiFiProvisioning] Signal: " + String(getSignalStrength()) + " dBm");
            }
        } else if (connectedToWiFi) {
            connectedToWiFi = false;
            Serial.println("[WiFiProvisioning] ✗ WiFi disconnected!");
        }
        return;
    }
    
    // Monitor provisioning timeout
    unsigned long elapsedTime = millis() - provisionStartTime;
    
    // Check if successfully provisioned
    if (WiFi.status() == WL_CONNECTED) {
        connectedToWiFi = true;
        provisioningActive = false;
        Serial.println("[WiFiProvisioning] ✓ Provisioning successful!");
        Serial.println("[WiFiProvisioning] Connected to: " + WiFi.SSID());
        Serial.println("[WiFiProvisioning] IP: " + WiFi.localIP().toString());
        Serial.println("[WiFiProvisioning] Signal: " + String(getSignalStrength()) + " dBm");
        return;
    }
    
    // Check for timeout
    if (elapsedTime > PROVISION_TIMEOUT_MS) {
        Serial.println("[WiFiProvisioning] ⚠️ Provisioning timeout!");
        Serial.println("[WiFiProvisioning] Continuing in offline mode (TestMode available)");
        Serial.println("[WiFiProvisioning] Type 'WIFI_RESET' in TestMode to try again");
        provisioningActive = false;
        return;
    }
    
    // Progress indicator every 30 seconds
    static unsigned long lastProgress = 0;
    if (millis() - lastProgress > 30000) {
        lastProgress = millis();
        unsigned long remainingMs = PROVISION_TIMEOUT_MS - elapsedTime;
        unsigned long remainingSec = remainingMs / 1000;
        Serial.println("[WiFiProvisioning] Still waiting for config... " + 
                      String(remainingSec) + "s remaining");
    }
}

bool BalboaWiFiProvisioning::isConnected() const {
    return WiFi.status() == WL_CONNECTED && connectedToWiFi;
}

String BalboaWiFiProvisioning::getIP() const {
    if (isConnected()) {
        return WiFi.localIP().toString();
    }
    return "Not connected";
}

int BalboaWiFiProvisioning::getSignalStrength() const {
    if (isConnected()) {
        return WiFi.RSSI();
    }
    return 0;
}

void BalboaWiFiProvisioning::resetCredentials() {
    Serial.println("[WiFiProvisioning] Resetting WiFi credentials...");
    wifiManager.resetSettings();
    connectedToWiFi = false;
    provisioningActive = true;
    provisionStartTime = millis();
    Serial.println("[WiFiProvisioning] Restarting ESP in 2 seconds...");
    delay(2000);
    ESP.restart();
}

String BalboaWiFiProvisioning::getStatus() const {
    if (provisioningActive) {
        return "PROVISIONING";
    } else if (isConnected()) {
        return "CONNECTED (" + WiFi.SSID() + ")";
    } else {
        return "OFFLINE";
    }
}
