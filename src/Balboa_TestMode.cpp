#include "Balboa_TestMode.h"
#include "FirmwareVersion.h"

BalboaTestMode::BalboaTestMode() {
}

void BalboaTestMode::begin(int baudRate) {
    Serial.begin(baudRate);
    delay(500);
    Serial.println("\n\n=== Balboa Test Mode Started ===");
    printHelp();
}

void BalboaTestMode::loop() {
    handleSerialInput();
    
    // Handle ongoing frame sequence
    if (sequenceRunning && currentSequence.size() > 0) {
        uint32_t now = millis();
        if (now - lastSequenceTimestamp >= sequenceIntervalMs) {
            if (currentSequenceIndex < currentSequence.size()) {
                injectFrame(currentSequence[currentSequenceIndex]);
                currentSequenceIndex++;
                lastSequenceTimestamp = now;
            } else {
                sequenceRunning = false;
                Serial.println("[TEST] Sequence complete");
            }
        }
    }
}

void BalboaTestMode::injectFrame(uint32_t frameData) {
    lastInjectedFrame = frameData;
    frameCount++;
    
    logFrame(frameData);
    
    if (frameCallback) {
        frameCallback(frameData);
    }
}

void BalboaTestMode::injectFrameSequence(const std::vector<uint32_t>& frames, uint32_t intervalMs) {
    currentSequence = frames;
    currentSequenceIndex = 0;
    sequenceIntervalMs = intervalMs;
    sequenceRunning = true;
    lastSequenceTimestamp = millis();
    Serial.println("[TEST] Starting sequence with " + String(frames.size()) + " frames");
}

void BalboaTestMode::runScenario(int scenarioNumber) {
    // Define test scenarios
    std::vector<uint32_t> scenario;
    String scenarioName;
    
    switch (scenarioNumber) {
        case 1:
            // Scenario 1: Normal operation (79°F, Light ON)
            scenario = {0x2F3704, 0x2F3704, 0x2F3704};
            scenarioName = "Normal Operation (79°F)";
            break;
            
        case 2:
            // Scenario 2: Temperature adjustment (Cool from 79 to 75°F)
            scenario = {
                0x2F3704, 0x2F3704, 0x2F3704,  // Start 79°F
                0x000000, 0x2F3704, 0x000000,  // Set mode with blanks
                0x2D3704, 0x000000, 0x2D3704,  // Cool to 75°F
                0x2D3704, 0x2D3704              // Stable at 75°F
            };
            scenarioName = "Temperature Adjustment (79→75°F)";
            break;
            
        case 3:
            // Scenario 3: Heater activation
            scenario = {
                0x2F3704, 0x2F3704,  // 79°F, heater OFF
                0x2F3F04, 0x2F3F04, 0x2F3F04,  // Heater ON
                0x2E3704, 0x2E3F04,  // 76°F, heater pulsing
                0x2F3704, 0x2F3704   // Stable
            };
            scenarioName = "Heater Activation";
            break;
            
        case 4:
            // Scenario 4: Error code (HH = High Heat)
            scenario = {
                0x2F3704, 0x2F3704,        // Normal
                0x1F7F5C, 0x1F7F5C, 0x1F7F5C,  // Error HH
                0x2F3704                   // Back to normal
            };
            scenarioName = "Error Code (HH)";
            break;
            
        case 5:
            // Scenario 5: Light and Jets toggling
            scenario = {
                0x2F3700,  // All OFF
                0x2F3702, 0x2F3702,  // Light ON
                0x2F3706, 0x2F3706,  // Light + Jets ON
                0x2F3704, 0x2F3704,  // Jets ON, Light OFF
                0x2F3700               // All OFF
            };
            scenarioName = "Light & Jets Toggle";
            break;
            
        case 6:
            // Scenario 6: Boot sequence
            scenario = {
                0x000000, 0x000000,  // Blank startup
                0x1F0000,            // Software version
                0x2F3704, 0x2F3704   // System ready
            };
            scenarioName = "Boot Sequence";
            break;
            
        default:
            Serial.println("[TEST] Unknown scenario: " + String(scenarioNumber));
            return;
    }
    
    Serial.println("[TEST] Running scenario " + String(scenarioNumber) + ": " + scenarioName);
    injectFrameSequence(scenario, 500);
}

void BalboaTestMode::onFrameInjected(FrameCallback callback) {
    frameCallback = callback;
}

void BalboaTestMode::onSerialCommand(SerialCallback callback) {
    serialCallback = callback;
}

String BalboaTestMode::getStatus() const {
    String status = "Status:\n";
    status += "  Frames injected: " + String(frameCount) + "\n";
    status += "  Last frame: 0x" + String(lastInjectedFrame, HEX) + "\n";
    status += "  Sequence running: " + String(sequenceRunning ? "YES" : "NO") + "\n";
    return status;
}

String BalboaTestMode::getLastFrameInfo() const {
    return formatFrameInfo(lastInjectedFrame);
}

void BalboaTestMode::stopSequence() {
    sequenceRunning = false;
    currentSequence.clear();
    Serial.println("[TEST] Sequence stopped");
}

void BalboaTestMode::printHelp() const {
    Serial.println("\n=== Available Commands ===");
    Serial.println("FRAME:0xHHHHHH        - Inject single frame (e.g., FRAME:0x2F3704)");
    Serial.println("SCENARIO:N            - Run scenario 1-6");
    Serial.println("SEQUENCE:F1,F2,F3    - Inject frame sequence (hex comma-separated)");
    Serial.println("STOP                  - Stop current sequence");
    Serial.println("STATUS                - Show test status");
    Serial.println("INFO                  - Show last frame details");
    Serial.println("HELP                  - Show this help");
    Serial.println("=========================\n");
}

void BalboaTestMode::handleSerialInput() {
    if (Serial.available() > 0) {
        String command = Serial.readStringUntil('\n');
        command.trim();
        
        if (command.length() > 0) {
            Serial.println("> " + command);
            handleCommand(command);
        }
    }
}

void BalboaTestMode::handleCommand(const String& command) {
    if (command.startsWith("FRAME:")) {
        parseFrameCommand(command.substring(6));
    }
    else if (command.startsWith("SCENARIO:")) {
        parseScenarioCommand(command.substring(9));
    }
    else if (command.startsWith("SEQUENCE:")) {
        parseSequenceCommand(command.substring(9));
    }
    else if (command == "STOP") {
        stopSequence();
    }
    else if (command == "STATUS") {
        Serial.println(getStatus());
    }
    else if (command == "INFO") {
        Serial.println("Firmware: " FIRMWARE_VERSION);
        Serial.println("Platform: ESP8266 (Wemos D1 mini)");
        Serial.println(getLastFrameInfo());
    }
    else if (command == "HELP") {
        printHelp();
    }
    else {
        Serial.println("Unknown command: " + command);
        printHelp();
    }
    
    if (serialCallback) {
        serialCallback(command);
    }
}

void BalboaTestMode::parseFrameCommand(const String& args) {
    // Parse hex frame: "0x2F3704" or "2F3704"
    String hexString = args;
    if (hexString.startsWith("0x") || hexString.startsWith("0X")) {
        hexString = hexString.substring(2);
    }
    
    // Convert hex string to uint32_t
    uint32_t frame = 0;
    for (int i = 0; i < hexString.length(); i++) {
        char c = hexString[i];
        frame = (frame << 4) | (isdigit(c) ? (c - '0') : (toupper(c) - 'A' + 10));
    }
    
    injectFrame(frame);
}

void BalboaTestMode::parseScenarioCommand(const String& args) {
    int scenarioNum = args.toInt();
    runScenario(scenarioNum);
}

void BalboaTestMode::parseSequenceCommand(const String& args) {
    std::vector<uint32_t> sequence;
    
    int lastComma = 0;
    for (size_t i = 0; i <= args.length(); i++) {
        if (args[i] == ',' || i == args.length()) {
            String frameStr = args.substring(lastComma, i);
            frameStr.trim();
            
            // Parse hex
            if (frameStr.length() > 0) {
                if (frameStr.startsWith("0x") || frameStr.startsWith("0X")) {
                    frameStr = frameStr.substring(2);
                }
                
                uint32_t frame = 0;
                for (int j = 0; j < frameStr.length(); j++) {
                    char c = frameStr[j];
                    frame = (frame << 4) | (isdigit(c) ? (c - '0') : (toupper(c) - 'A' + 10));
                }
                sequence.push_back(frame);
            }
            
            lastComma = i + 1;
        }
    }
    
    if (sequence.size() > 0) {
        injectFrameSequence(sequence);
    } else {
        Serial.println("[TEST] Invalid sequence format");
    }
}

String BalboaTestMode::formatFrameInfo(uint32_t frame) const {
    String info = "Frame 0x";
    info += String(frame, HEX);
    info += ":\n";
    
    uint8_t p1 = (frame >> 17) & 0x7F;
    uint8_t p2 = (frame >> 10) & 0x7F;
    uint8_t p3 = (frame >> 3) & 0x7F;
    uint8_t p4 = frame & 0x7;
    
    info += "  P1: 0x" + String(p1, HEX) + "\n";
    info += "  P2: 0x" + String(p2, HEX) + "\n";
    info += "  P3: 0x" + String(p3, HEX) + "\n";
    info += "  P4: 0x" + String(p4, HEX) + "\n";
    
    int heater = (p1 >> 2) & 0x1;
    int jets = (p4 >> 2) & 0x1;
    int light = (p4 >> 1) & 0x1;
    
    info += "  Heater: " + String(heater ? "ON" : "OFF") + "\n";
    info += "  Jets: " + String(jets ? "ON" : "OFF") + "\n";
    info += "  Light: " + String(light ? "ON" : "OFF") + "\n";
    
    if (p2 == 0x00 && p3 == 0x00) {
        info += "  Mode: SET MODE (blank)\n";
    }
    
    return info;
}

void BalboaTestMode::logFrame(uint32_t frame) {
    Serial.print("[#");
    Serial.print(frameCount);
    Serial.print("] Injected frame 0x");
    Serial.println(String(frame, HEX));
}
