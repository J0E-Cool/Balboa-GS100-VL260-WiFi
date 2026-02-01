#ifndef BALBOA_TEST_MODE_H
#define BALBOA_TEST_MODE_H

#include <Arduino.h>
#include <string>
#include <vector>
#include <functional>

/**
 * Balboa Test Mode - ESP8266 Testing Without Hardware
 * 
 * Allows testing of the Balboa interface with:
 * 1. Serial commands to inject frames
 * 2. Web dashboard for frame injection and monitoring
 * 3. Simulated frame sequences for realistic testing
 */

class BalboaTestMode {
public:
    typedef std::function<void(uint32_t)> FrameCallback;
    typedef std::function<void(const String&)> SerialCallback;
    
    BalboaTestMode();
    
    // Enable/disable test mode
    void begin(int baudRate = 115200);
    void loop();
    
    // Simulate frame injection
    void injectFrame(uint32_t frameData);
    void injectFrameSequence(const std::vector<uint32_t>& frames, uint32_t intervalMs = 500);
    void runScenario(int scenarioNumber);
    
    // Callbacks when frames are injected
    void onFrameInjected(FrameCallback callback);
    void onSerialCommand(SerialCallback callback);
    
    // Status and control
    String getStatus() const;
    String getLastFrameInfo() const;
    void stopSequence();
    
    // Command help
    void printHelp() const;
    
private:
    FrameCallback frameCallback = nullptr;
    SerialCallback serialCallback = nullptr;
    
    bool sequenceRunning = false;
    std::vector<uint32_t> currentSequence;
    size_t currentSequenceIndex = 0;
    uint32_t lastSequenceTimestamp = 0;
    uint32_t sequenceIntervalMs = 500;
    
    uint32_t lastInjectedFrame = 0;
    uint32_t frameCount = 0;
    
    void handleSerialInput();
    void handleCommand(const String& command);
    void parseFrameCommand(const String& args);
    void parseScenarioCommand(const String& args);
    void parseSequenceCommand(const String& args);
    
    String formatFrameInfo(uint32_t frame) const;
    void logFrame(uint32_t frame);
};

#endif
