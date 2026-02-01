#include <Arduino.h>
#include "Balboa_VL260_Interface.h"
#include "Balboa_TestMode.h"
#include "Balboa_WiFiProvisioning.h"
#include "Balboa_WiFi.h"
#include "Balboa_WebDashboard.h"
#include "config.h"

/**
 * Example: ESP8266 Testing Setup (Simplified)
 * 
 * This example demonstrates how to:
 * 1. Use test mode via Serial for frame injection
 * 2. Integrate with the Balboa interface callbacks
 * 3. Monitor spa state in real-time
 */

// Pin definitions (test mode doesn't need actual hardware pins)
#define PIN_CLK    D5   // Would be clock in real setup
#define PIN_DATA   D6   // Would be data in real setup
#define PIN_WARM   D1   // Would be warm button in real setup
#define PIN_COOL   D2   // Would be cool button in real setup
#define PIN_LIGHT  D4   // Would be light button in real setup
#define PIN_JETS   D3   // Would be jets button in real setup

// Global instances
BalboaVL260_Interface spa(PIN_CLK, PIN_DATA, PIN_WARM, PIN_COOL, PIN_LIGHT, PIN_JETS, true);
BalboaTestMode testMode;
BalboaWiFiProvisioning wifiProvisioning;
BalboaWiFi wifi;
BalboaWebDashboard dashboard(80);

void setup() {
    Serial.begin(115200);
    delay(500);
    
    Serial.println("\n\n=== Balboa ESP8266 System Starting ===");
    Serial.println("Platform: ESP8266 (Wemos D1 mini)");
    Serial.println("Firmware: TestMode + WiFi Provisioning + WebDashboard");
    
    // Initialize WiFi Provisioning (captive portal + credential management)
    Serial.println("\n[System] Initializing WiFi Provisioning...");
    wifiProvisioning.begin();
    
    // Initialize WebDashboard (will serve setup portal if needed)
    Serial.println("[System] Initializing WebDashboard...");
    dashboard.begin();
    
    // Initialize test mode
    Serial.println("[System] Initializing TestMode...");
    testMode.begin(115200);
    
    // When frames are injected via test mode, process them
    testMode.onFrameInjected([](uint32_t frame) {
        Serial.println("[FRAME INJECTED] 0x" + String(frame, HEX));
    });
    
    // Register spa callbacks
    spa.onTemperatureChanged([](float temp) {
        Serial.println("[CALLBACK] Temperature changed: " + String(temp) + "°C");
    });
    
    spa.onLightStateChanged([](bool state) {
        Serial.println("[CALLBACK] Light: " + String(state ? "ON" : "OFF"));
    });
    
    spa.onJetsStateChanged([](bool state) {
        Serial.println("[CALLBACK] Jets: " + String(state ? "ON" : "OFF"));
    });
    
    spa.onHeaterStateChanged([](bool state) {
        Serial.println("[CALLBACK] Heater: " + String(state ? "ON" : "OFF"));
    });
    
    spa.onStatusMessageChanged([](const String& message) {
        Serial.println("[CALLBACK] Status message: " + message);
    });
    
    // Print available commands
    Serial.println("\n=== Available Commands ===");
    Serial.println("HELP              - Show all commands");
    Serial.println("STATUS            - Show current spa state");
    Serial.println("INFO              - Show system information");
    Serial.println("FRAME:0xHHHHHH    - Inject custom frame");
    Serial.println("SCENARIO:N        - Run scenario (1-6)");
    Serial.println("SEQUENCE:NAME     - Run frame sequence");
    Serial.println("STOP              - Stop current sequence");
    Serial.println("\nType 'HELP' to see detailed help.\n");
}

void loop() {
    // Process spa frame data
    spa.loop();
    
    // Process test mode commands
    testMode.loop();
    
    // Process WiFi provisioning and connections
    wifiProvisioning.loop();
    
    // Process WebDashboard HTTP requests (only if WiFi connected)
    if (wifiProvisioning.isConnected()) {
        dashboard.loop();
    }
}
