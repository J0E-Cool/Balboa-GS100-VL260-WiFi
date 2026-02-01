#ifndef TEST_FRAMES_H
#define TEST_FRAMES_H

#include <cstdint>
#include <vector>
#include <string>

/**
 * Realistic Balboa spa display frames for testing
 * Frame format: 24-bit payload from VL260 display
 * Bit layout: P1(7) P2(7) P3(7) P4(3)
 */

struct TestFrame {
    uint32_t frameData;
    float expectedTemp;
    int expectedJets;      // 0=off, 1=on, -1=unknown
    int expectedLight;     // 0=off, 1=on, -1=unknown
    int expectedHeater;    // 0=off, 1=on, -1=unknown
    std::string description;
};

class TestFrameDataset {
public:
    // Scenario 1: Normal operation at 79°F, Light ON, Heater OFF, Jets OFF
    static const std::vector<TestFrame> normalOperationSequence();
    
    // Scenario 2: User adjusts temperature (presses cool to 75°F)
    static const std::vector<TestFrame> temperatureAdjustmentSequence();
    
    // Scenario 3: Heater turns on (reaching target temperature)
    static const std::vector<TestFrame> heaterActivationSequence();
    
    // Scenario 4: Error code display (HH = High Heat)
    static const std::vector<TestFrame> errorCodeSequence();
    
    // Scenario 5: Boot sequence detection
    static const std::vector<TestFrame> bootSequence();
    
    // Scenario 6: Light and Jets toggling
    static const std::vector<TestFrame> lightJetsToggleSequence();
    
    // Get all test scenarios
    static const std::vector<std::vector<TestFrame>> allScenarios();
};

// Frame decoding helpers
class FrameDecoder {
public:
    static float decodeTemperature(uint32_t frame);
    static int getJetsState(uint32_t frame);
    static int getLightState(uint32_t frame);
    static int getHeaterState(uint32_t frame);
    static std::string getStatusMessage(uint32_t frame);
    static bool isZeroFrame(uint32_t frame);  // Set mode detection
    static bool isBootFrame(uint32_t frame);   // Boot sequence detection
};

#endif
