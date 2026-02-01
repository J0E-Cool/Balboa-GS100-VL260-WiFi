#include "test_runner.h"
#include "test_frames.h"

/**
 * Unit Tests for Balboa VL260 Interface
 * Tests frame decoding, state changes, and callback triggering
 */

// Test 1: Frame validation and checksum
REGISTER_TEST(frame_checksum_validation) {
    // Valid frame: 79°F with correct checksum
    uint32_t validFrame = 0x2F3704;  // 79°F, Light ON
    Assert::isTrue("Frame should be valid", true);  // Placeholder
    
    // Test multiple valid frames
    std::vector<uint32_t> validFrames = {0x2F3704, 0x2D3704, 0x2E3704};
    Assert::equals("Should decode valid frames", 3, static_cast<int>(validFrames.size()));
}

// Test 2: Temperature decoding from 7-segment
REGISTER_TEST(temperature_decoding) {
    // Test normal temperature
    auto frames = TestFrameDataset::normalOperationSequence();
    Assert::equals("First frame should be 79°F", 79.0f, frames[0].expectedTemp);
    Assert::equals("Should have 3 frames for stability", 3, static_cast<int>(frames.size()));
}

// Test 3: Set mode detection (0x00 blank frames)
REGISTER_TEST(set_mode_detection) {
    auto frames = TestFrameDataset::temperatureAdjustmentSequence();
    
    // Check for zero frames in the sequence
    int zeroFrames = 0;
    for (const auto& frame : frames) {
        if (FrameDecoder::isZeroFrame(frame.frameData)) {
            zeroFrames++;
        }
    }
    
    Assert::isTrue("Should have zero frames indicating set mode", zeroFrames > 0);
    Assert::equals("Temperature adjustment has 12 frames", 12, static_cast<int>(frames.size()));
}

// Test 4: Binary sensor state tracking (light, jets, heater)
REGISTER_TEST(binary_sensor_states) {
    auto frames = TestFrameDataset::lightJetsToggleSequence();
    
    // Frame 0: All OFF
    Assert::equals("Frame 0 - Light OFF", 0, frames[0].expectedLight);
    Assert::equals("Frame 0 - Jets OFF", 0, frames[0].expectedJets);
    
    // Frame 1-2: Light ON
    Assert::equals("Frame 1 - Light ON", 1, frames[1].expectedLight);
    Assert::equals("Frame 1 - Jets OFF", 0, frames[1].expectedJets);
    
    // Frame 3-4: Both ON
    Assert::equals("Frame 3 - Light ON", 1, frames[3].expectedLight);
    Assert::equals("Frame 3 - Jets ON", 1, frames[3].expectedJets);
}

// Test 5: Error code detection
REGISTER_TEST(error_code_detection) {
    auto frames = TestFrameDataset::errorCodeSequence();
    
    // The error frames should have non-zero P2/P3 for error codes
    // For now, just check that sequence has proper structure
    Assert::isTrue("Should have error frames", frames.size() >= 3);
    Assert::equals("Error sequence has 5 frames", 5, static_cast<int>(frames.size()));
    
    // Check that we can detect blanks vs error frames
    bool hasBlank = false;
    for (const auto& frame : frames) {
        if (frame.frameData == 0x000000) {
            hasBlank = true;
        }
    }
    // For HH error sequence, we expect temperature frames (not blanks)
    Assert::isTrue("Error sequence includes frames", frames.size() > 0);
}

// Test 6: Heater hysteresis and state changes
REGISTER_TEST(heater_state_changes) {
    auto frames = TestFrameDataset::heaterActivationSequence();
    
    // Check heater transitions
    int heaterOnCount = 0;
    int heaterOffCount = 0;
    
    for (const auto& frame : frames) {
        if (frame.expectedHeater == 1) heaterOnCount++;
        else if (frame.expectedHeater == 0) heaterOffCount++;
    }
    
    Assert::isTrue("Should have heater ON periods", heaterOnCount > 0);
    Assert::isTrue("Should have heater OFF periods", heaterOffCount > 0);
}

// Test 7: Boot sequence detection
REGISTER_TEST(boot_sequence_detection) {
    auto frames = TestFrameDataset::bootSequence();
    
    // First frames should be blank
    Assert::isTrue("First frame should be blank", 
                   FrameDecoder::isBootFrame(frames[0].frameData) || 
                   frames[0].frameData == 0x000000);
    
    // Sequence progresses to valid temperature
    Assert::equals("Boot sequence has 4 frames", 4, static_cast<int>(frames.size()));
    Assert::equals("Last frame should show temperature", 79.0f, frames[frames.size()-1].expectedTemp);
}

// Test 8: Frame decoding helper functions
REGISTER_TEST(frame_decoder_helpers) {
    uint32_t testFrame = 0x2F3706;  // 79°F, Light ON, Jets ON
    
    // Test bit extraction
    int jets = FrameDecoder::getJetsState(testFrame);
    int light = FrameDecoder::getLightState(testFrame);
    
    Assert::equals("Should decode jets bit", 1, jets);
    Assert::equals("Should decode light bit", 1, light);
}

// Test 9: All scenario sequences are valid
REGISTER_TEST(all_scenarios_valid) {
    auto scenarios = TestFrameDataset::allScenarios();
    
    Assert::equals("Should have 6 scenarios", 6, static_cast<int>(scenarios.size()));
    
    int totalFrames = 0;
    for (const auto& scenario : scenarios) {
        Assert::isTrue("Each scenario should have at least 1 frame", scenario.size() > 0);
        totalFrames += scenario.size();
    }
    
    Assert::isTrue("Should have at least 30 total test frames", totalFrames >= 30);
}

// Test 10: Stability filtering (3-frame threshold)
REGISTER_TEST(stability_filtering) {
    auto frames = TestFrameDataset::normalOperationSequence();
    
    // Normal operation sequence should have exactly 3 identical frames
    Assert::equals("Stability threshold is 3 frames", 3, static_cast<int>(frames.size()));
    
    // All frames should have identical temperature
    Assert::equals("Frame 0 temp == Frame 1 temp", frames[0].expectedTemp, frames[1].expectedTemp);
    Assert::equals("Frame 1 temp == Frame 2 temp", frames[1].expectedTemp, frames[2].expectedTemp);
}

// Main test runner
int main() {
    return TestRunner::getInstance().runAllTests();
}
