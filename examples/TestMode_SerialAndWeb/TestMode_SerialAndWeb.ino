#include <Arduino.h>
#include "Balboa_VL260_Interface.h"
#include "Balboa_TestMode.h"
#include "Balboa_WebDashboard.h"

/**
 * Example: ESP8266 Testing Setup
 * 
 * This example demonstrates how to:
 * 1. Use test mode via Serial for frame injection
 * 2. Use web dashboard for browser-based testing
 * 3. Integrate with the Balboa interface callbacks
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
BalboaWebDashboard dashboard;

void setup() {
    Serial.begin(115200);
    delay(500);
    
    Serial.println("\n=== Balboa ESP8266 Test Setup ===");
    
    // Initialize test mode
    testMode.begin(115200);
    
    // When frames are injected via test mode, process them
    testMode.onFrameInjected([](uint32_t frame) {
        Serial.println("[FRAME INJECTED] 0x" + String(frame, HEX));
        
        // In a real setup, the ISR would decode this
        // For testing, we manually inject into the interface
        // spa.injectFrame(frame);  // Note: Would need this method in real interface
    });
    
    // Register spa callbacks
    spa.onTemperatureChanged([](float temp) {
        Serial.println("[CALLBACK] Temperature changed: " + String(temp));
        dashboard.setTemperature(temp);
    });
    
    spa.onLightStateChanged([](bool state) {
        Serial.println("[CALLBACK] Light: " + String(state ? "ON" : "OFF"));
        dashboard.setLight(state);
    });
    
    spa.onJetsStateChanged([](bool state) {
        Serial.println("[CALLBACK] Jets: " + String(state ? "ON" : "OFF"));
        dashboard.setJets(state);
    });
    
    spa.onHeaterStateChanged([](bool state) {
        Serial.println("[CALLBACK] Heater: " + String(state ? "ON" : "OFF"));
        dashboard.setHeater(state);
    });
    
    // Optional: Initialize web dashboard
    // Uncomment if WiFi is connected
    /*
    dashboard.begin();  // Port 80
    Serial.println("Web Dashboard: http://" + WiFi.localIP().toString());
    */
    
    Serial.println("\nTest mode ready. Type HELP for commands.");
}

void loop() {
    // Process test mode commands
    testMode.loop();
    
    // Process web dashboard requests
    // dashboard.loop();
    
    // In real setup: spa.loop() would process actual interrupt-driven frames
    // spa.loop();
}

/**
 * Serial Test Commands:
 * 
 * FRAME:0x2F3704        - Inject 79°F with Light ON
 * SCENARIO:1            - Normal operation (79°F)
 * SCENARIO:2            - Temperature adjustment (79°F → 75°F)
 * SCENARIO:3            - Heater activation
 * SCENARIO:4            - Error code (HH)
 * SCENARIO:5            - Light/Jets toggle
 * SCENARIO:6            - Boot sequence
 * 
 * Example sequence:
 * SCENARIO:2            - Runs temperature adjustment test
 * STATUS                - Shows test status
 * INFO                  - Shows last frame details
 */
