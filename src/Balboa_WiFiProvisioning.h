#pragma once

#include <Arduino.h>
#include <WiFiManager.h>

/**
 * WiFi Provisioning Module for Balboa ESP8266
 * 
 * Handles credential provisioning via:
 * - Captive portal when no credentials stored
 * - AP mode with web interface for WiFi setup
 * - EEPROM persistence of credentials
 * - Auto-reconnect with timeout fallback
 */
class BalboaWiFiProvisioning {
public:
    BalboaWiFiProvisioning();
    
    /**
     * Initialize WiFi provisioning
     * - Checks for stored credentials
     * - Starts AP + captive portal if needed
     * - Auto-connects if credentials exist
     */
    void begin();
    
    /**
     * Process WiFi provisioning
     * - Handle captive portal requests
     * - Manage connection timeouts
     * - Return to normal after successful connection
     */
    void loop();
    
    /**
     * Check if WiFi is connected
     */
    bool isConnected() const;
    
    /**
     * Get current WiFi IP address
     */
    String getIP() const;
    
    /**
     * Get WiFi signal strength in dBm
     */
    int getSignalStrength() const;
    
    /**
     * Reset WiFi credentials and restart provisioning
     */
    void resetCredentials();
    
    /**
     * Get provisioning status
     */
    String getStatus() const;
    
private:
    WiFiManager wifiManager;
    unsigned long provisionStartTime;
    bool provisioningActive;
    bool connectedToWiFi;
    
    // Timeouts
    static constexpr unsigned long PROVISION_TIMEOUT_MS = 5 * 60 * 1000;  // 5 minutes
    static constexpr unsigned long AP_TIMEOUT_MS = 3 * 60 * 1000;         // 3 minutes
    
    // Callbacks
    void onWiFiConnected();
    void onAPStarted();
};
