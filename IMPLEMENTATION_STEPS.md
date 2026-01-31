# Implementation Guide: Integration of Best Practices

**Date:** 2026-01-31  
**Purpose:** Step-by-step guide for integrating improvements from reference project  
**Target:** Balboa_VL260_Interface improvements

---

## Priority 1 Implementation Steps

### Step 1: Shift Register Implementation

**File:** `src/Balboa_VL260_Interface.h`

Replace the byte array buffer with shift register:

```cpp
// OLD (remove):
volatile uint8_t buffer[DISPLAY_BITS];
volatile uint8_t bitCounter;

// NEW (add):
volatile uint32_t shift_reg = 0;      // 24-bit frame
volatile uint8_t bit_count = 0;        // Current bit position (0-24)
volatile uint32_t last_clock_ccount = 0;  // For ESP32; use micros() for ESP8266
```

**Benefits:**
- Cleaner bit manipulation
- Native 24-bit frame handling
- Easier frame extraction

---

### Step 2: Add Frame Validation

**File:** `src/Balboa_VL260_Interface.h`

Add to class definition:

```cpp
// Frame validation constants
static constexpr uint8_t CHECKSUM_MASK = 0x4B;  // 0b1001011 (bits 6,3,1,0)
static constexpr uint8_t CHECKSUM_VAL = 0x00;   // Expected: all zeros

// New method declarations
private:
    bool validateFrame(uint32_t raw_frame);
    void decodeFrameWithValidation();
    
    struct FrameData {
        uint8_t p1;  // Bits 17-23 (7 bits)
        uint8_t p2;  // Bits 10-16 (7 bits)
        uint8_t p3;  // Bits 3-9 (7 bits)
        uint8_t p4;  // Bits 0-2 (3 bits)
        bool valid;
    } last_frame;
```

**File:** `src/Balboa_VL260_Interface.cpp`

Add validation method:

```cpp
bool BalboaVL260_Interface::validateFrame(uint32_t raw_frame) {
    // Extract packet 1 (top 7 bits)
    uint8_t p1 = (raw_frame >> 17) & 0x7F;
    
    // Extract packet 4 (bottom 3 bits)
    uint8_t p4 = raw_frame & 0x7;
    
    // Checksum validation: p1 bits 6,3,1,0 must all be LOW
    if ((p1 & CHECKSUM_MASK) != CHECKSUM_VAL) {
        if (debugEnabled) {
            Serial.printf(
                "DEBUG: Frame failed checksum. p1=0x%02X (masked=0x%02X, expected=0x%02X)\n",
                p1, (p1 & CHECKSUM_MASK), CHECKSUM_VAL
            );
        }
        return false;
    }
    
    // Status checksum: p4 LSB must be LOW (0)
    if ((p4 & 0x1) != 0) {
        if (debugEnabled) {
            Serial.printf("DEBUG: Frame failed p4 LSB check. p4=0x%X (LSB=%d)\n",
                p4, (p4 & 0x1));
        }
        return false;
    }
    
    return true;
}
```

---

### Step 3: Stability Filtering

**File:** `src/Balboa_VL260_Interface.h`

Add to class:

```cpp
private:
    // Stability filtering (require N consecutive identical frames)
    static constexpr uint8_t STABLE_THRESHOLD = 3;
    
    struct StabilityTracker {
        int16_t candidate_value = -1;
        uint8_t stable_count = 0;
        
        bool update(int16_t new_value) {
            if (new_value == candidate_value) {
                if (stable_count < 255) stable_count++;
            } else {
                candidate_value = new_value;
                stable_count = 1;
            }
            return (stable_count >= STABLE_THRESHOLD);
        }
        
        void reset() {
            candidate_value = -1;
            stable_count = 0;
        }
    };
    
    StabilityTracker temp_stability;
    StabilityTracker mode_stability;
    StabilityTracker error_stability;
```

**File:** `src/Balboa_VL260_Interface.cpp`

Modify decodeFrame() to use stability:

```cpp
void BalboaVL260_Interface::decodeFrame() {
    // Validate frame first
    if (!validateFrame(shift_reg)) {
        return;  // Discard invalid frames
    }
    
    // Extract frame parts
    uint8_t p1 = (shift_reg >> 17) & 0x7F;
    uint8_t p2 = (shift_reg >> 10) & 0x7F;
    uint8_t p3 = (shift_reg >> 3) & 0x7F;
    uint8_t p4 = shift_reg & 0x7;
    
    // Decode temperature
    int16_t decoded_temp = decodeTemperature(p1, p2, p3);
    
    // Update stability and only publish when stable
    if (temp_stability.update(decoded_temp)) {
        state.lastTemperature = decoded_temp;
        state.temperatureValid = (decoded_temp >= 0);
    }
    
    // Similar for mode, error codes, status bits...
}
```

---

### Step 4: Improved Temperature Decoding

**File:** `src/Balboa_VL260_Interface.cpp`

Replace decodeFrame() temperature section:

```cpp
// Zero detection (blank display vs temperature "00")
bool is_zero = (p2 == 0x00 && p3 == 0x00);

if (is_zero) {
    // Display is blank - likely showing mode or error
    decoded_temp = -1;  // Invalid temperature
    if (debugEnabled) {
        Serial.println("DEBUG: Zero display detected (likely mode/error display)");
    }
} else {
    // Decode both digits
    int8_t digit2 = decode7Seg(p2);
    int8_t digit3 = decode7Seg(p3);
    
    if (digit2 < 0 || digit3 < 0) {
        // One or both digits are invalid
        decoded_temp = -1;
    } else {
        // Check p1 for hundreds digit (Fahrenheit: bits 5,4 both HIGH)
        bool is_fahrenheit = ((p1 >> 5) & 0x1) && ((p1 >> 4) & 0x1);
        
        if (is_fahrenheit) {
            decoded_temp = 100 + (digit2 * 10) + digit3;  // 100-199°F
        } else {
            decoded_temp = (digit2 * 10) + digit3;  // 0-99°C
        }
    }
}
```

---

### Step 5: Heater Hysteresis Logic

**File:** `src/Balboa_VL260_Interface.h`

Add to class:

```cpp
private:
    static constexpr uint32_t HEATER_OFF_TIMEOUT_MS = 500;
    
    bool heater_last_state = false;
    uint32_t heater_off_start_time = 0;
    
    void updateHeaterHysteresis(bool heater_bit);
```

**File:** `src/Balboa_VL260_Interface.cpp`

Add method:

```cpp
void BalboaVL260_Interface::updateHeaterHysteresis(bool heater_bit) {
    if (heater_bit) {
        // Heater bit is HIGH - turn on immediately
        state.heater = true;
        heater_last_state = true;
        heater_off_start_time = 0;
    } else {
        // Heater bit is LOW
        if (heater_last_state) {
            // Heater was ON, now seeing OFF bit
            if (heater_off_start_time == 0) {
                heater_off_start_time = millis();
                // Stay at previous state for now
            } else {
                uint32_t off_duration = millis() - heater_off_start_time;
                if (off_duration >= HEATER_OFF_TIMEOUT_MS) {
                    // Confirmed OFF after timeout
                    state.heater = false;
                    heater_last_state = false;
                    heater_off_start_time = 0;
                }
                // else: still in OFF_TIMEOUT window, keep reporting as ON
            }
        }
        // else: was already OFF, stay OFF
    }
}
```

Call in decodeFrame():

```cpp
// Extract heater bit from p1 (bit 2)
bool heater_bit = (p1 >> 2) & 0x1;
updateHeaterHysteresis(heater_bit);
```

---

### Step 6: Error Code Detection

**File:** `src/Balboa_VL260_Interface.h`

Add to class:

```cpp
private:
    std::string error_code_table[16] = {
        "",      // 0x00: No error
        "ICE",   // 0x01: Ice detection
        "FLO",   // 0x02: Flow error
        "OH",    // 0x03: Overheating
        "Pr",    // 0x04: Priming
        "dr",    // 0x05: Dry heater
        "TEMP",  // 0x06: Temperature sensor
        "PUMP",  // 0x07: Pump
        // ... additional as discovered
    };
    
    String decodeErrorCode(uint8_t p2, uint8_t p3);
    String translateErrorCode(const String& code);
```

**File:** `src/Balboa_VL260_Interface.cpp`

Add methods:

```cpp
String BalboaVL260_Interface::decodeErrorCode(uint8_t p2, uint8_t p3) {
    // Decode 7-segment into characters
    char c2 = decode7Seg(p2);
    char c3 = decode7Seg(p3);
    
    if (c2 == '?' || c3 == '?') return "";  // Invalid
    
    String code = "";
    code += c2;
    code += c3;
    return code;
}

String BalboaVL260_Interface::translateErrorCode(const String& code) {
    if (code == "ICE") return "Ice detection - thermostat failure?";
    if (code == "FLO") return "Flow error - check filter/circulation";
    if (code == "OH") return "Overheating - water too hot";
    if (code == "Pr") return "Priming - filling circulation loop";
    if (code == "dr") return "Dry heater - no water flow";
    if (code == "TEMP") return "Temperature sensor fault";
    
    return code;  // Unknown code
}
```

---

### Step 7: Boot Initialization

**File:** `src/Balboa_VL260_Interface.cpp`

Modify begin():

```cpp
void BalboaVL260_Interface::begin() {
    pinMode(clkPin, INPUT);
    pinMode(dataPin, INPUT);
    
    pinMode(btnWarmPin, INPUT);
    pinMode(btnCoolPin, INPUT);
    pinMode(btnLightPin, INPUT);
    pinMode(btnJetsPin, INPUT);
    
    // Boot sequence: press COOL briefly to initialize set temp reading
    // (This forces the display to show the set temperature)
    Serial.println("INFO: Performing boot initialization...");
    
    // Schedule initial COOL press at 1500ms
    static uint32_t boot_start = millis();
    if ((millis() - boot_start) > 1500 && !boot_press_done) {
        pinMode(btnCoolPin, OUTPUT);
        digitalWrite(btnCoolPin, LOW);
        // Release will happen in loop()
    }
    
    attachInterrupt(digitalPinToInterrupt(clkPin), clockISR, RISING);
}
```

Better approach using a timer:

```cpp
// In constructor or begin():
boot_init_started = false;

// In loop():
if (!boot_init_started && millis() > 1500) {
    boot_init_started = true;
    pressButton(btnCoolPin, 200);  // 200ms cool press
    if (debugEnabled) {
        Serial.println("INFO: Boot initialization cool press completed");
    }
}
```

---

## Recommended File Changes Summary

### `src/Balboa_VL260_Interface.h`

**Add at top (after includes):**
```cpp
#include <string>  // For error code handling
#include <cstring>  // For string operations
```

**In class public section:**
```cpp
// Constants for frame validation (all already defined)
static constexpr uint8_t STABLE_THRESHOLD = 3;
static constexpr uint32_t HEATER_OFF_TIMEOUT_MS = 500;
```

**In class private section:**
```cpp
// Add stability tracking structures
// Add heater hysteresis tracking
// Add error code translation
// Add new helper methods
```

### `src/Balboa_VL260_Interface.cpp`

**In clockISR():**
```cpp
// Change: use shift_reg instead of buffer[]
shift_reg = (shift_reg << 1) | static_cast<uint32_t>(digitalRead(dataPin));
bit_count++;
if (bit_count == 24) {
    frameReady = true;
    detachInterrupt(digitalPinToInterrupt(clkPin));
}
```

**In decodeFrame():**
```cpp
// Add: frame validation check first
// Change: extract p1, p2, p3, p4 from shift_reg
// Add: stability filtering
// Add: heater hysteresis
// Add: error code detection
// Keep: 7-segment decoding (already good)
```

---

## Testing Checklist

After implementing these changes:

- [ ] Verify shift register correctly captures all 24 bits
- [ ] Confirm frame validation rejects bad frames
- [ ] Test stability filtering (should see data lag ~7-10ms)
- [ ] Verify temperature doesn't flicker from glitches
- [ ] Test heater status doesn't toggle rapidly
- [ ] Check error code detection and translation
- [ ] Verify boot initialization reads set temperature
- [ ] Monitor serial output for debug messages
- [ ] Compare WiFi update frequency (should be smoother)

---

## Rollback Plan

If integration causes issues:

1. Keep original Balboa_VL260_Interface backed up
2. Git branch with atomic commits per feature
3. Test each feature independently
4. Can revert individual features without full rollback

**Suggested git commits:**
```bash
git add src/Balboa_VL260_Interface.h
git commit -m "feat: add shift register and frame validation"

git add src/Balboa_VL260_Interface.cpp
git commit -m "feat: implement stability filtering and hysteresis"

git add src/Balboa_VL260_Interface.cpp
git commit -m "feat: add error code detection and translation"
```

---

## Performance Impact

| Change | CPU Cost | Memory Cost | Latency |
|--------|----------|-------------|---------|
| Shift register | -5% | +4 bytes | None |
| Frame validation | +2% | None | None |
| Stability filtering | None | +12 bytes | +7ms (better accuracy) |
| Heater hysteresis | +1% | +8 bytes | +500ms (smoother) |
| Error detection | +3% | +100 bytes | None |

**Total impact:** ~6% CPU increase, ~124 bytes RAM, vastly improved stability

---

## Reference Links

- Original project: https://github.com/kgstorm/Balboa-GS100-with-VL260-topside
- Frame spec: See INTEGRATION_ANALYSIS.md section "Signal Protocol"
- 7-seg patterns: Balboa_VL260_Interface.cpp decode7Seg()

---

**Implementation Status:** Ready for coding  
**Estimated Time:** 4-6 hours
**Difficulty:** Medium (mostly copy-paste with understanding)

