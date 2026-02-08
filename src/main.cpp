#include <Arduino.h>
#include "Balboa_VL260_Interface.h"
#include "Balboa_TestMode.h"
#include "Balboa_WiFiProvisioning.h"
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

// Pin definitions
#define PIN_CLK    D5   // Clock (GPIO14) - bleibt unverändert
#define PIN_DATA   D6   // Data (GPIO12) - bleibt unverändert
#define PIN_WARM   D7   // Warm button (GPIO13) - neu
#define PIN_COOL   D0   // Cool button (GPIO16) - geändert von D8 wegen Pull-Down!
#define PIN_LIGHT  D1   // Light button (GPIO5) - neu
#define PIN_JETS   D2   // Jets button (GPIO4) - neu
#define PIN_LED    LED_BUILTIN  // Status LED (D4/GPIO2) - jetzt frei!

// Global instances
BalboaVL260_Interface spa(PIN_CLK, PIN_DATA, PIN_WARM, PIN_COOL, PIN_LIGHT, PIN_JETS, true);
BalboaTestMode testMode;
BalboaWiFiProvisioning wifiProvisioning;
BalboaWebDashboard dashboard(80);

// LED Status
unsigned long lastHeartbeat = 0;
const unsigned long HEARTBEAT_INTERVAL = 3000;  // 3s pause
const unsigned long HEARTBEAT_BLINK = 100;       // 100ms blink (länger als vorher)
bool ledBlinking = false;
unsigned long ledBlinkStart = 0;
const unsigned long BUTTON_BLINK_DURATION = 300; // 300ms for button press (deutlich sichtbar)

void setup() {
    Serial.begin(115200);
    delay(500);
    
    // Initialize LED
    pinMode(PIN_LED, OUTPUT);
    digitalWrite(PIN_LED, HIGH);  // LED off (inverted on ESP8266)
    
    Serial.println("\n\n=== Balboa ESP8266 System Starting ===");
    Serial.println("Platform: ESP8266 (Wemos D1 mini)");
    Serial.println("Firmware: TestMode + WiFi Provisioning + WebDashboard");
    
    // Initialize Balboa interface (GPIO pins for buttons)
    Serial.println("\n[System] Initializing Balboa VL260 Interface...");
    spa.begin();
    
    // Initialize test mode FIRST (always available)
    Serial.println("[System] Initializing TestMode...");
    testMode.begin(115200);
    
    // Initialize WiFi Provisioning (captive portal + credential management)
    Serial.println("[System] Initializing WiFi Provisioning...");
    wifiProvisioning.begin();
    
    // Initialize WebDashboard (will be activated after WiFi connects)
    Serial.println("[System] Initializing WebDashboard...");
    dashboard.begin();
    
    // Connect WebDashboard buttons to Balboa interface
    dashboard.onButtonPress([&](const String& button) {
        Serial.println("[System] Button pressed via WebDashboard: '" + button + "'");
        
        // LED feedback for button press
        ledBlinking = true;
        ledBlinkStart = millis();
        digitalWrite(PIN_LED, LOW);  // LED on (inverted)
        Serial.println("[LED] Button blink started");
        
        // DIRECT GPIO TEST - bypass spa interface
        String btn = button;
        btn.toUpperCase();
        
        if (btn == "WARM") {
            // Increase target temperature using backend
            if (spa.increaseTargetTemp()) {
                int newTemp = spa.getManualTargetTemperature();
                Serial.println("[DEBUG] WARM: Zieltemperatur erhöht auf " + String(newTemp) + "°C");
            } else {
                Serial.println("[DEBUG] WARM: Maximum erreicht (40°C)");
            }
            
            // Send GPIO pulse
            Serial.println("[DEBUG] Testing D7 directly...");
            pinMode(D7, OUTPUT);
            digitalWrite(D7, HIGH);
            delay(10);
            digitalWrite(D7, LOW);
            delay(120);
            digitalWrite(D7, HIGH);
            delay(10);
            pinMode(D7, INPUT_PULLUP);
            Serial.println("[DEBUG] D7 test complete");
        } else if (btn == "COOL") {
            // Decrease target temperature using backend
            if (spa.decreaseTargetTemp()) {
                int newTemp = spa.getManualTargetTemperature();
                Serial.println("[DEBUG] COOL: Zieltemperatur verringert auf " + String(newTemp) + "°C");
            } else {
                Serial.println("[DEBUG] COOL: Minimum erreicht (20°C)");
            }
            
            // Send GPIO pulse
            Serial.println("[DEBUG] Testing D0 directly...");
            pinMode(D0, OUTPUT);
            digitalWrite(D0, HIGH);
            delay(10);
            digitalWrite(D0, LOW);
            delay(120);
            digitalWrite(D0, HIGH);
            delay(10);
            pinMode(D0, INPUT_PULLUP);
            Serial.println("[DEBUG] D0 test complete");
        } else if (btn == "LIGHT") {
            Serial.println("[DEBUG] Testing D1 directly...");
            pinMode(D1, OUTPUT);
            digitalWrite(D1, HIGH);
            delay(10);
            digitalWrite(D1, LOW);
            delay(120);
            digitalWrite(D1, HIGH);
            delay(10);
            pinMode(D1, INPUT_PULLUP);
            Serial.println("[DEBUG] D1 test complete");
        } else if (btn == "JETS") {
            Serial.println("[DEBUG] Testing D2 directly...");
            pinMode(D2, OUTPUT);
            digitalWrite(D2, HIGH);
            delay(10);
            digitalWrite(D2, LOW);
            delay(120);
            digitalWrite(D2, HIGH);
            delay(10);
            pinMode(D2, INPUT_PULLUP);
            Serial.println("[DEBUG] D2 test complete");
        } else if (btn == "MODE_ECO") {
            Serial.println("[MODE] Setze ECO Modus...");
            if (spa.setEco()) {
                Serial.println("[MODE] ECO Modus erfolgreich gesetzt");
            } else {
                Serial.println("[MODE] Fehler beim Setzen von ECO (Spa nicht verbunden?)");
            }
        } else if (btn == "MODE_STANDARD") {
            Serial.println("[MODE] Setze STANDARD Modus...");
            if (spa.setStandard()) {
                Serial.println("[MODE] STANDARD Modus erfolgreich gesetzt");
            } else {
                Serial.println("[MODE] Fehler beim Setzen von STANDARD (Spa nicht verbunden?)");
            }
        } else if (btn == "MODE_SLEEP") {
            Serial.println("[MODE] Setze SLEEP Modus...");
            if (spa.setSleep()) {
                Serial.println("[MODE] SLEEP Modus erfolgreich gesetzt");
            } else {
                Serial.println("[MODE] Fehler beim Setzen von SLEEP (Spa nicht verbunden?)");
            }
        } else {
            Serial.println("[ERROR] Unknown button: '" + button + "'");
        }
    });
    
    // When frames are injected via test mode, process them
    testMode.onFrameInjected([](uint32_t frame) {
        Serial.println("[FRAME INJECTED] 0x" + String(frame, HEX));
    });
    
    // Initialize default target temperature in dashboard from backend
    dashboard.setTargetTemperature(spa.getManualTargetTemperature());
    dashboard.setTempFromSpa(spa.isTemperatureFromSpa());
    dashboard.setMode(spa.modeToString());
    
    // Register spa callbacks - update both Serial and WebDashboard
    spa.onTemperatureChanged([](float temp) {
        Serial.println("[CALLBACK] Temperature changed: " + String(temp) + "°C");
        dashboard.setTemperature(temp);
        dashboard.setTempFromSpa(spa.isTemperatureFromSpa());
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
    
    spa.onStatusMessageChanged([](const String& message) {
        Serial.println("[CALLBACK] Status message: " + message);
        dashboard.setStatusMessage(message);
    });
    
    spa.onModeChanged([](SpaMode mode) {
        String modeStr = spa.modeToString(mode);
        Serial.println("[CALLBACK] Modus geändert: " + modeStr);
        dashboard.setMode(modeStr);
    });
    
    // Register manual target temp callback
    spa.onManualTargetTempChanged([](int temp) {
        Serial.println("[CALLBACK] Manuelle Zieltemperatur: " + String(temp) + "°C");
        dashboard.setTargetTemperature(temp);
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
    // LED Status Management
    unsigned long now = millis();
    
    // Handle button blink (has priority)
    if (ledBlinking) {
        if (now - ledBlinkStart >= BUTTON_BLINK_DURATION) {
            digitalWrite(PIN_LED, HIGH);  // LED off
            ledBlinking = false;
            lastHeartbeat = now;  // Reset heartbeat timer
            Serial.println("[LED] Button blink ended");
        }
    }
    // Heartbeat: Long pause (3s), short blink (50ms)
    else {
        if (now - lastHeartbeat >= HEARTBEAT_INTERVAL) {
            digitalWrite(PIN_LED, LOW);  // LED on
            delay(HEARTBEAT_BLINK);
            digitalWrite(PIN_LED, HIGH); // LED off
            lastHeartbeat = now;
        }
    }
    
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
