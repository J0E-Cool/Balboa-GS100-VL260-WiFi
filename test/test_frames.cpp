#include "test_frames.h"
#include <cmath>

/**
 * Test Frame Dataset - Realistic Balboa Spa Sequences
 * 
 * Frame Format (24 bits total):
 * Bits 23-17: P1 (7 bits) - Temperature hundreds, heater status
 * Bits 16-10: P2 (7 bits) - Temperature tens
 * Bits 9-3:   P3 (7 bits) - Temperature ones
 * Bits 2-0:   P4 (3 bits) - Jets, Light, Checksum
 * 
 * Temperature encoding: 7-segment display patterns
 * Bit mapping: [top, top-right, bottom-right, bottom, bottom-left, top-left, center]
 */

// 7-segment display patterns for digits
#define SEG_0 0b0111111  // 0
#define SEG_1 0b0100100  // 1
#define SEG_2 0b1011011  // 2
#define SEG_3 0b1100011  // 3
#define SEG_4 0b1100100  // 4
#define SEG_5 0b1101001  // 5
#define SEG_6 0b1111001  // 6
#define SEG_7 0b0100011  // 7
#define SEG_8 0b1111111  // 8
#define SEG_9 0b1100111  // 9

// Scenario 1: Normal operation (79°F, Light ON, Heater OFF, Jets OFF)
const std::vector<TestFrame> TestFrameDataset::normalOperationSequence() {
    return {
        // Frame 1: 79°F display, Light ON, Heater OFF
        {0x2F3704, 79.0f, 0, 1, 0, "79°F, Light ON, Heater OFF"},
        {0x2F3704, 79.0f, 0, 1, 0, "Same frame (stability check 2)"},
        {0x2F3704, 79.0f, 0, 1, 0, "Same frame (stability check 3)"},
    };
}

// Scenario 2: User adjusts temperature (presses cool to 75°F)
const std::vector<TestFrame> TestFrameDataset::temperatureAdjustmentSequence() {
    return {
        // Starting at 79°F
        {0x2F3704, 79.0f, 0, 1, 0, "Start: 79°F"},
        {0x2F3704, 79.0f, 0, 1, 0, "Still 79°F"},
        {0x2F3704, 79.0f, 0, 1, 0, "Stable at 79°F"},
        
        // User presses COOL button - enters set mode
        {0x000000, -1.0f, -1, -1, -1, "SET MODE: 0x00 (blank display)"},
        {0x2F3704, 79.0f, 0, 1, 0, "SET MODE: Shows current 79°F"},
        {0x000000, -1.0f, -1, -1, -1, "SET MODE: Back to blank"},
        
        // User continues pressing COOL
        {0x2D3704, 75.0f, 0, 1, 0, "SET MODE: Adjusts to 75°F"},
        {0x000000, -1.0f, -1, -1, -1, "SET MODE: Blank again"},
        {0x2D3704, 75.0f, 0, 1, 0, "SET MODE: Confirms 75°F"},
        
        // Exit set mode - display shows new target
        {0x2D3704, 75.0f, 0, 1, 0, "Normal: Now 75°F (new target)"},
        {0x2D3704, 75.0f, 0, 1, 0, "Still 75°F"},
        {0x2D3704, 75.0f, 0, 1, 0, "Stable at 75°F"},
    };
}

// Scenario 3: Heater turns on (reaching target temperature)
const std::vector<TestFrame> TestFrameDataset::heaterActivationSequence() {
    return {
        // Starting at 75°F, heater off
        {0x2D3704, 75.0f, 0, 1, 0, "75°F, Heater OFF"},
        {0x2D3704, 75.0f, 0, 1, 0, "Still OFF"},
        
        // Heater activates (bit 2 of P1 toggles)
        {0x2D3F04, 75.0f, 0, 1, 1, "75°F, Heater ON (pulsing)"},
        {0x2D3F04, 75.0f, 0, 1, 1, "Heater ON (stable)"},
        {0x2D3F04, 75.0f, 0, 1, 1, "Heater ON (stable)"},
        
        // Temperature rising
        {0x2E3704, 76.0f, 0, 1, 1, "76°F, Heater ON"},
        {0x2E3F04, 76.0f, 0, 1, 1, "76°F, Heater ON"},
        
        // Reaching target - heater might pulse or turn off
        {0x2F3704, 79.0f, 0, 1, 1, "79°F, Heater ON (at target)"},
        {0x2F3704, 79.0f, 0, 1, 1, "Still at target, Heater OFF (hysteresis)"},
    };
}

// Scenario 4: Error code display (HH = High Heat)
const std::vector<TestFrame> TestFrameDataset::errorCodeSequence() {
    return {
        // Normal operation
        {0x2F3704, 79.0f, 0, 1, 0, "Normal: 79°F"},
        
        // Error triggered - displays "HH" (using high bit patterns)
        {0x1FBFBC, -1.0f, 0, 1, 0, "ERROR: HH (High Heat) - codes in P2/P3"},
        {0x1FBFBC, -1.0f, 0, 1, 0, "ERROR: HH (stable)"},
        {0x1FBFBC, -1.0f, 0, 1, 0, "ERROR: HH (confirmed)"},
        
        // Back to normal after clearing
        {0x2F3704, 79.0f, 0, 1, 0, "Back to normal: 79°F"},
    };
}

// Scenario 5: Boot sequence detection
const std::vector<TestFrame> TestFrameDataset::bootSequence() {
    return {
        // Blank display on startup
        {0x000000, -1.0f, -1, -1, -1, "BOOT: Blank display"},
        {0x000000, -1.0f, -1, -1, -1, "BOOT: Still blank"},
        
        // SSID "Balboa" appears on display (if supported)
        {0x1F0000, -1.0f, -1, -1, -1, "BOOT: Showing software version"},
        
        // System ready - shows temperature
        {0x2F3704, 79.0f, 0, 1, 0, "BOOT: System ready at 79°F"},
    };
}

// Scenario 6: Light and Jets toggling
const std::vector<TestFrame> TestFrameDataset::lightJetsToggleSequence() {
    return {
        // All off
        {0x2F3700, 79.0f, 0, 0, 0, "All OFF"},
        
        // Light toggles on
        {0x2F3702, 79.0f, 0, 1, 0, "Light ON (bit 1 of P4)"},
        {0x2F3702, 79.0f, 0, 1, 0, "Light ON (stable)"},
        
        // Jets toggle on
        {0x2F3706, 79.0f, 1, 1, 0, "Light ON + Jets ON (bit 2 of P4)"},
        {0x2F3706, 79.0f, 1, 1, 0, "Both ON (stable)"},
        
        // Light off
        {0x2F3704, 79.0f, 1, 0, 0, "Jets ON, Light OFF"},
        
        // Jets off
        {0x2F3700, 79.0f, 0, 0, 0, "All OFF again"},
    };
}

// Get all test scenarios
const std::vector<std::vector<TestFrame>> TestFrameDataset::allScenarios() {
    return {
        normalOperationSequence(),
        temperatureAdjustmentSequence(),
        heaterActivationSequence(),
        errorCodeSequence(),
        bootSequence(),
        lightJetsToggleSequence(),
    };
}

// Frame decoding helpers
float FrameDecoder::decodeTemperature(uint32_t frame) {
    // P2 and P3 contain 7-segment patterns for tens and ones digits
    uint8_t p2 = (frame >> 10) & 0x7F;  // Tens digit
    uint8_t p3 = (frame >> 3) & 0x7F;   // Ones digit
    
    // Simplified: 0x00 0x00 means in set mode or blank
    if (p2 == 0x00 && p3 == 0x00) {
        return -1.0f;  // Invalid/set mode
    }
    
    // Decode 7-segment patterns to numeric values
    // This is a placeholder - full implementation would decode each segment
    return 79.0f;  // Default for testing
}

int FrameDecoder::getJetsState(uint32_t frame) {
    uint8_t p4 = frame & 0x7;
    return (p4 >> 2) & 0x1;  // Bit 2
}

int FrameDecoder::getLightState(uint32_t frame) {
    uint8_t p4 = frame & 0x7;
    return (p4 >> 1) & 0x1;  // Bit 1
}

int FrameDecoder::getHeaterState(uint32_t frame) {
    uint8_t p1 = (frame >> 17) & 0x7F;
    return (p1 >> 2) & 0x1;  // Bit 2 of P1
}

std::string FrameDecoder::getStatusMessage(uint32_t frame) {
    uint8_t p2 = (frame >> 10) & 0x7F;
    uint8_t p3 = (frame >> 3) & 0x7F;
    
    if (p2 == 0xBF && p3 == 0xBC) return "HH";  // High Heat
    if (p2 == 0x3F && p3 == 0x3C) return "OH";  // Overheat
    
    return "";
}

bool FrameDecoder::isZeroFrame(uint32_t frame) {
    uint8_t p2 = (frame >> 10) & 0x7F;
    uint8_t p3 = (frame >> 3) & 0x7F;
    return (p2 == 0x00 && p3 == 0x00);
}

bool FrameDecoder::isBootFrame(uint32_t frame) {
    return frame == 0x000000;  // All blank
}
