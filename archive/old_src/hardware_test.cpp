/**
 * Hardware Test Firmware for ESP8266 Balboa Controller
 * 
 * This firmware tests all GPIO pins and hardware connections
 * WITHOUT requiring connection to the spa display/control board.
 * 
 * Use with oscilloscope or logic analyzer to verify:
 * - Pin functionality
 * - Voltage levels (3.3V)
 * - Signal integrity
 * - Button input circuits
 * - Pull-up/pull-down resistors
 * 
 * Upload this instead of main.cpp for hardware verification.
 */

#include <Arduino.h>

// Pin definitions (same as production)
#define PIN_CLK    D5   // GPIO14 - Clock output (to display)
#define PIN_DATA   D6   // GPIO12 - Data input (from display)
#define PIN_WARM   D1   // GPIO5  - Warm button output
#define PIN_COOL   D2   // GPIO4  - Cool button output
#define PIN_LIGHT  D4   // GPIO2  - Light button output
#define PIN_JETS   D3   // GPIO0  - Jets button output
#define PIN_LED    LED_BUILTIN  // Built-in LED (D4/GPIO2)

// Test mode selection
enum TestMode {
    MODE_PIN_SWEEP,         // Cycle through all output pins
    MODE_FREQUENCY_TEST,    // Generate test frequencies on CLK pin
    MODE_BUTTON_SIMULATION, // Simulate button presses
    MODE_INPUT_MONITOR,     // Monitor DATA pin for signals
    MODE_ALL_ON,            // All outputs HIGH
    MODE_ALL_OFF,           // All outputs LOW
    MODE_BLINK_TEST         // Blink pattern on all pins
};

TestMode currentMode = MODE_PIN_SWEEP;
uint32_t lastModeChange = 0;
const uint32_t MODE_DURATION_MS = 10000;  // 10 seconds per mode

// Output pins array for easy iteration
const uint8_t outputPins[] = {PIN_CLK, PIN_WARM, PIN_COOL, PIN_LIGHT, PIN_JETS};
const char* outputNames[] = {"CLK(D5)", "WARM(D1)", "COOL(D2)", "LIGHT(D4)", "JETS(D3)"};
const uint8_t numOutputPins = 5;

// Test state
uint8_t currentPin = 0;
uint32_t lastPinChange = 0;
uint32_t lastSerialUpdate = 0;
bool ledState = false;

void setup() {
    Serial.begin(115200);
    delay(1000);
    
    // Print header
    Serial.println("\n\n");
    Serial.println("========================================");
    Serial.println("  BALBOA ESP8266 HARDWARE TEST MODE");
    Serial.println("========================================");
    Serial.println("Firmware Version: 1.0");
    Serial.println("Platform: ESP8266 (Wemos D1 mini)");
    Serial.println("Build Date: " __DATE__ " " __TIME__);
    Serial.println();
    
    // Configure all output pins
    Serial.println("Configuring GPIO pins...");
    for (uint8_t i = 0; i < numOutputPins; i++) {
        pinMode(outputPins[i], OUTPUT);
        digitalWrite(outputPins[i], LOW);
        Serial.print("  ");
        Serial.print(outputNames[i]);
        Serial.println(" -> OUTPUT");
    }
    
    // Configure input pin
    pinMode(PIN_DATA, INPUT);
    Serial.println("  DATA(D6) -> INPUT");
    
    // Configure built-in LED
    pinMode(PIN_LED, OUTPUT);
    digitalWrite(PIN_LED, HIGH);  // LED off (inverted)
    Serial.println("  LED -> OUTPUT");
    
    Serial.println();
    Serial.println("Hardware test starting...");
    Serial.println("Connect oscilloscope to pins D1-D6");
    Serial.println("Cycle time: 10 seconds per mode");
    Serial.println();
    
    lastModeChange = millis();
    lastSerialUpdate = millis();
}

void printModeInfo(TestMode mode) {
    Serial.println("\n========================================");
    Serial.print("MODE: ");
    
    switch(mode) {
        case MODE_PIN_SWEEP:
            Serial.println("PIN SWEEP");
            Serial.println("Each pin goes HIGH for 1 second");
            Serial.println("Watch: One pin active at a time");
            Serial.println("Expected: HIGH = 3.3V, LOW = 0V");
            break;
            
        case MODE_FREQUENCY_TEST:
            Serial.println("FREQUENCY TEST");
            Serial.println("CLK pin generates test frequencies:");
            Serial.println("  1 Hz -> 500ms HIGH, 500ms LOW");
            Serial.println("  10 Hz -> 50ms HIGH, 50ms LOW");
            Serial.println("  100 Hz -> 5ms HIGH, 5ms LOW");
            Serial.println("  1 kHz -> 0.5ms HIGH, 0.5ms LOW");
            Serial.println("Watch: CLK(D5) with oscilloscope");
            break;
            
        case MODE_BUTTON_SIMULATION:
            Serial.println("BUTTON SIMULATION");
            Serial.println("Simulates button press sequence:");
            Serial.println("  WARM -> COOL -> LIGHT -> JETS");
            Serial.println("Each press: 120ms LOW (active)");
            Serial.println("Watch: Button pins go LOW briefly");
            break;
            
        case MODE_INPUT_MONITOR:
            Serial.println("INPUT MONITOR");
            Serial.println("Monitoring DATA pin (D6)");
            Serial.println("Connect test signal to D6");
            Serial.println("Serial will report state changes");
            Serial.println("Expected: 0V = LOW, 3.3V = HIGH");
            break;
            
        case MODE_ALL_ON:
            Serial.println("ALL OUTPUTS HIGH");
            Serial.println("All output pins set to 3.3V");
            Serial.println("Watch: All pins should be HIGH");
            Serial.println("Measure: Voltage at each pin");
            break;
            
        case MODE_ALL_OFF:
            Serial.println("ALL OUTPUTS LOW");
            Serial.println("All output pins set to 0V");
            Serial.println("Watch: All pins should be LOW");
            Serial.println("Measure: Voltage should be 0V");
            break;
            
        case MODE_BLINK_TEST:
            Serial.println("BLINK TEST");
            Serial.println("All pins blink in unison");
            Serial.println("Pattern: 200ms ON, 200ms OFF");
            Serial.println("Watch: Synchronized blinking");
            break;
    }
    
    Serial.println("========================================");
}

void runPinSweep() {
    uint32_t now = millis();
    
    // Change pin every 1 second
    if (now - lastPinChange >= 1000) {
        // Turn off current pin
        if (currentPin > 0) {
            digitalWrite(outputPins[currentPin - 1], LOW);
        } else {
            digitalWrite(outputPins[numOutputPins - 1], LOW);
        }
        
        // Turn on next pin
        digitalWrite(outputPins[currentPin], HIGH);
        
        Serial.print("[PIN SWEEP] ");
        Serial.print(outputNames[currentPin]);
        Serial.println(" -> HIGH");
        
        currentPin = (currentPin + 1) % numOutputPins;
        lastPinChange = now;
    }
}

void runFrequencyTest() {
    static uint32_t freqStartTime = 0;
    static uint8_t freqStep = 0;
    static uint32_t lastToggle = 0;
    static bool state = false;
    
    uint32_t now = millis();
    
    // Switch frequency every 2 seconds
    if (now - freqStartTime >= 2000) {
        freqStartTime = now;
        freqStep = (freqStep + 1) % 4;
        
        Serial.print("[FREQ TEST] ");
        switch(freqStep) {
            case 0: Serial.println("1 Hz (500ms period)"); break;
            case 1: Serial.println("10 Hz (50ms period)"); break;
            case 2: Serial.println("100 Hz (5ms period)"); break;
            case 3: Serial.println("1 kHz (0.5ms period)"); break;
        }
    }
    
    // Generate frequency
    uint32_t period = 0;
    switch(freqStep) {
        case 0: period = 500; break;   // 1 Hz
        case 1: period = 50; break;    // 10 Hz
        case 2: period = 5; break;     // 100 Hz
        case 3: 
            // For 1kHz, use delayMicroseconds instead of millis
            digitalWrite(PIN_CLK, HIGH);
            delayMicroseconds(500);
            digitalWrite(PIN_CLK, LOW);
            delayMicroseconds(500);
            return;
    }
    
    if (now - lastToggle >= period) {
        state = !state;
        digitalWrite(PIN_CLK, state ? HIGH : LOW);
        lastToggle = now;
    }
}

void runButtonSimulation() {
    static uint32_t lastPress = 0;
    static uint8_t buttonIndex = 0;
    static bool pressing = false;
    static uint32_t pressStartTime = 0;
    
    uint32_t now = millis();
    
    if (pressing) {
        // Release button after 120ms
        if (now - pressStartTime >= 120) {
            digitalWrite(outputPins[buttonIndex + 1], HIGH);  // Button pins start at index 1
            pressing = false;
            
            Serial.print("[BUTTON] ");
            Serial.print(outputNames[buttonIndex + 1]);
            Serial.println(" RELEASED");
            
            buttonIndex = (buttonIndex + 1) % 4;  // 4 buttons
        }
    } else {
        // Press next button every 2 seconds
        if (now - lastPress >= 2000) {
            digitalWrite(outputPins[buttonIndex + 1], LOW);  // Active LOW
            pressing = true;
            pressStartTime = now;
            lastPress = now;
            
            Serial.print("[BUTTON] ");
            Serial.print(outputNames[buttonIndex + 1]);
            Serial.println(" PRESSED");
        }
    }
}

void runInputMonitor() {
    static bool lastState = LOW;
    static uint32_t lastChange = 0;
    static uint32_t stateCount = 0;
    
    bool currentState = digitalRead(PIN_DATA);
    
    if (currentState != lastState) {
        uint32_t now = millis();
        uint32_t duration = now - lastChange;
        
        Serial.print("[INPUT] DATA(D6) = ");
        Serial.print(currentState ? "HIGH" : "LOW");
        Serial.print(" (after ");
        Serial.print(duration);
        Serial.print("ms, count: ");
        Serial.print(++stateCount);
        Serial.println(")");
        
        lastState = currentState;
        lastChange = now;
    }
}

void runAllOn() {
    static bool initialized = false;
    if (!initialized) {
        for (uint8_t i = 0; i < numOutputPins; i++) {
            digitalWrite(outputPins[i], HIGH);
        }
        Serial.println("[ALL ON] All pins set to HIGH (3.3V)");
        initialized = true;
    }
}

void runAllOff() {
    static bool initialized = false;
    if (!initialized) {
        for (uint8_t i = 0; i < numOutputPins; i++) {
            digitalWrite(outputPins[i], LOW);
        }
        Serial.println("[ALL OFF] All pins set to LOW (0V)");
        initialized = true;
    }
}

void runBlinkTest() {
    static uint32_t lastBlink = 0;
    static bool state = false;
    
    uint32_t now = millis();
    
    if (now - lastBlink >= 200) {
        state = !state;
        for (uint8_t i = 0; i < numOutputPins; i++) {
            digitalWrite(outputPins[i], state ? HIGH : LOW);
        }
        
        Serial.print("[BLINK] All pins -> ");
        Serial.println(state ? "HIGH" : "LOW");
        
        lastBlink = now;
    }
}

void loop() {
    uint32_t now = millis();
    
    // Check for mode change
    if (now - lastModeChange >= MODE_DURATION_MS) {
        // Move to next mode
        currentMode = (TestMode)((currentMode + 1) % 7);
        lastModeChange = now;
        
        // Reset all pins
        for (uint8_t i = 0; i < numOutputPins; i++) {
            digitalWrite(outputPins[i], LOW);
        }
        
        printModeInfo(currentMode);
    }
    
    // Run current test mode
    switch(currentMode) {
        case MODE_PIN_SWEEP:
            runPinSweep();
            break;
        case MODE_FREQUENCY_TEST:
            runFrequencyTest();
            break;
        case MODE_BUTTON_SIMULATION:
            runButtonSimulation();
            break;
        case MODE_INPUT_MONITOR:
            runInputMonitor();
            break;
        case MODE_ALL_ON:
            runAllOn();
            break;
        case MODE_ALL_OFF:
            runAllOff();
            break;
        case MODE_BLINK_TEST:
            runBlinkTest();
            break;
    }
    
    // Blink built-in LED to show activity
    if (now - lastSerialUpdate >= 1000) {
        ledState = !ledState;
        digitalWrite(PIN_LED, !ledState);  // Inverted
        lastSerialUpdate = now;
    }
    
    // Check for serial commands
    if (Serial.available()) {
        String cmd = Serial.readStringUntil('\n');
        cmd.trim();
        cmd.toUpperCase();
        
        if (cmd == "HELP" || cmd == "?") {
            Serial.println("\n=== HARDWARE TEST COMMANDS ===");
            Serial.println("HELP      - Show this help");
            Serial.println("STATUS    - Show current mode and pin states");
            Serial.println("1-7       - Jump to specific test mode");
            Serial.println("NEXT      - Skip to next test mode");
            Serial.println("RESTART   - Restart test sequence");
            Serial.println("INFO      - Show system information");
        }
        else if (cmd == "STATUS") {
            Serial.println("\n=== CURRENT STATUS ===");
            Serial.print("Mode: ");
            Serial.println(currentMode);
            Serial.print("Uptime: ");
            Serial.print(millis() / 1000);
            Serial.println(" seconds");
            Serial.println("\nPin States:");
            for (uint8_t i = 0; i < numOutputPins; i++) {
                Serial.print("  ");
                Serial.print(outputNames[i]);
                Serial.print(": ");
                Serial.println(digitalRead(outputPins[i]) ? "HIGH" : "LOW");
            }
            Serial.print("  DATA(D6): ");
            Serial.println(digitalRead(PIN_DATA) ? "HIGH" : "LOW");
        }
        else if (cmd == "INFO") {
            Serial.println("\n=== SYSTEM INFO ===");
            Serial.print("Chip ID: ");
            Serial.println(ESP.getChipId(), HEX);
            Serial.print("Flash Size: ");
            Serial.print(ESP.getFlashChipSize() / 1024);
            Serial.println(" KB");
            Serial.print("Free Heap: ");
            Serial.print(ESP.getFreeHeap());
            Serial.println(" bytes");
            Serial.print("CPU Frequency: ");
            Serial.print(ESP.getCpuFreqMHz());
            Serial.println(" MHz");
        }
        else if (cmd == "NEXT" || cmd == "N") {
            currentMode = (TestMode)((currentMode + 1) % 7);
            lastModeChange = now;
            printModeInfo(currentMode);
        }
        else if (cmd == "RESTART" || cmd == "R") {
            currentMode = MODE_PIN_SWEEP;
            lastModeChange = now;
            Serial.println("Test sequence restarted");
            printModeInfo(currentMode);
        }
        else if (cmd.length() == 1 && cmd[0] >= '1' && cmd[0] <= '7') {
            currentMode = (TestMode)(cmd[0] - '1');
            lastModeChange = now;
            printModeInfo(currentMode);
        }
    }
}
