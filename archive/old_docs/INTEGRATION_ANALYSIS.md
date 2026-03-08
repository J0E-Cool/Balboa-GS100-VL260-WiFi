# Comparative Analysis: Balboa-GS100 Project Integration Study

**Date:** 2026-01-31  
**Reference Project:** https://github.com/kgstorm/Balboa-GS100-with-VL260-topside  
**Subject:** Technical Analysis & Integration Recommendations

---

## Executive Summary

The reference project (kgstorm) provides a highly polished ESP32-based implementation with Home Assistant integration. While it uses different hardware (ESP32 vs ESP8266), many architectural patterns and signal processing techniques are superior to the current implementation and should be adopted.

### Key Advantages to Integrate:

1. **Signal Validation & Checksum** - Frame integrity checking with bitmask validation
2. **Stability Filtering** - Multi-frame verification before publishing state changes
3. **Button Control Architecture** - Clean GPIO output handling with timing control
4. **7-Segment Decoder** - More comprehensive character set with fallback handling
5. **Error Code Translation** - Display error messages as human-readable text
6. **Heater Hysteresis Logic** - Smart on/off debouncing for heater state
7. **Home Assistant Integration** - Complete MQTT/esphome integration pattern
8. **Web UI/Card** - Professional Lovelace custom card for HomeAssistant

---

## Detailed Technical Comparison

### 1. Signal Protocol & Frame Assembly

#### Current Implementation (Your Project)
```cpp
// Simple bit-by-bit assembly
if (displayDataBuffer[clockBitCounter] = digitalRead(displayPin));
clockBitCounter++;
if (clockBitCounter == totalDataBits) frameReady = true;
```

**Issues:**
- No frame validation
- No checksum verification
- No gap-based cycle detection (timeout only)

#### Reference Implementation (kgstorm)
```cpp
// Shift register with proper cycle detection
volatile uint32_t shift_reg = 0;
volatile uint8_t bit_count = 0;

// Cycle detection using FRAME_GAP_US (3000 µs)
if (now - last_clock_ccount > SAMPLE_DELAY_CYCLES) {
    bitCounter = 0;  // Reset on long gap
}

shift_reg = (shift_reg << 1) | bit;
if (bitCounter == 24) frameReady = true;
```

**Advantages:**
- 24-bit shift register for cleaner data handling
- CPU cycle counting for precise timing (no esp_timer calls in ISR)
- Automatic reset on frame gap detection
- Better suited for 24-bit frame structure

**Recommendation:** ✅ **ADOPT** shift register approach for cleaner bit assembly

---

### 2. Frame Validation & Checksum

#### Current Implementation
- **None** - accepts all frames regardless of validity
- Relies on stability filtering for bad data rejection

#### Reference Implementation
```cpp
// Frame structure validation with bitmask
const uint8_t checksum_mask = 0x4B;  // 0b1001011
const uint8_t checksum_val  = 0x00;  // expected zeros in bits 6,3,1,0

uint8_t p1 = (out >> 17) & 0x7F;  // top 7 bits
if ((p1 & checksum_mask) != checksum_val) {
    ESP_LOGW(TAG, "Frame fails checksum");
    return;  // Discard invalid frame
}

// Also check p4 LSB == 0
uint8_t p4 = out & 0x7;
if ((p4 & 0x1) != 0) return;  // Checksum bit must be 0
```

**Benefits:**
- Rejects corrupted frames immediately
- Reduces spurious state changes
- Aligns with protocol specification
- Zero CPU cost (bitwise operations only)

**Recommendation:** ✅ **STRONGLY ADOPT** - Add frame validation to decodeFrame()

---

### 3. Stability Filtering

#### Current Implementation
- Binary change detection (previous vs current)
- Publishes on first change

#### Reference Implementation
```cpp
// Multi-frame stability threshold (3 consecutive identical frames)
static constexpr uint8_t STABLE_THRESHOLD = 3;

// For each decoded value, track stability counter:
if (candidate_is_zero == is_zero) {
    if (stable_zero < 255) stable_zero++;
} else {
    candidate_is_zero = is_zero;
    stable_zero = 1;  // Reset on change
}

// Only publish when stable
if (stable_zero >= STABLE_THRESHOLD) {
    publish_value(current_value);
}
```

**Benefits:**
- Filters noise from single-frame glitches
- Reduces WiFi/MQTT traffic
- Prevents spurious display updates
- ~7ms delay before publishing (3 frames × 2.4ms)

**Recommendation:** ✅ **ADOPT** - Implement STABLE_THRESHOLD filtering in BalboaVL260_Interface

---

### 4. Heater Hysteresis Logic

#### Current Implementation
- Binary on/off following bit state
- No debouncing

#### Reference Implementation
```cpp
// Immediate ON, delayed OFF
const uint32_t HEATER_OFF_TIMEOUT_MS = 500;  // Wait 500ms before turning off
uint32_t last_heater_off_time = 0;

if (cur_heater == 1) {
    pub_heater = 1;  // Turn ON immediately
    last_heater_off_time = 0;
} else {
    // cur_heater == 0
    if (last_heater == 1) {
        // Heater was on, now seeing OFF bit
        if (last_heater_off_time == 0) 
            last_heater_off_time = now;
        
        if ((now - last_heater_off_time) >= HEATER_OFF_TIMEOUT_MS) {
            pub_heater = 0;  // Now we turn off
            last_heater_off_time = 0;
        }
    }
}
```

**Benefits:**
- Handles bit 2 of p1 which pulses while heater is on
- Single OFF bit doesn't cause false shutoff
- Still responds quickly to heater activation
- Matches real spa controller behavior

**Recommendation:** ✅ **ADOPT** - Critical for accurate heater status monitoring

---

### 5. Button Control & GPIO Management

#### Current Implementation
```cpp
// In VL260_Interface
void pressButton(uint8_t pin, uint16_t ms = 120) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
    delay(ms);
    pinMode(pin, INPUT);
}

void pressWarm()  { pressButton(PIN_BTN_WARM); }
void pressCool()  { pressButton(PIN_BTN_COOL); }
```

**Strengths:**
- Clean, simple interface
- Good for ESP8266

**Issues:**
- No timing verification
- No state feedback
- No boot sequence initialization

#### Reference Implementation (ESPHome)
```cpp
// Setup: press COOL button shortly after boot
void setup() override {
    gpio_set_direction((gpio_num_t)PIN_WRITE_BTN2, GPIO_MODE_OUTPUT);
    gpio_set_level((gpio_num_t)PIN_WRITE_BTN2, 0);

    this->set_timeout("boot_press_cool_on", 1500, [this]() {
        gpio_set_level((gpio_num_t)PIN_WRITE_BTN2, 1);
        last_set_sent_time_ms = esphome::millis();
    });
    this->set_timeout("boot_press_cool_off", 1700, [this]() {
        gpio_set_level((gpio_num_t)PIN_WRITE_BTN2, 0);
    });
}

// General button press
void pressButton(uint8_t pin, uint16_t ms = 120) {
    while (inFrame) delay(1);  // Wait for frame to complete
    
    gpio_set_level((gpio_num_t)pin, 1);   // Pin HIGH
    delay(ms);
    gpio_set_level((gpio_num_t)pin, 0);   // Pin LOW
}
```

**Advantages:**
- Boot initialization ensures set temp is discovered
- Frame synchronization prevents timing collisions
- More robust GPIO handling
- Pin state is HIGH when pressed (inverted logic if using optocouplers)

**Recommendation:** ⚠️ **PARTIAL ADOPT** - Keep current approach but consider:
- Boot-time COOL button press initialization
- Optional frame-sync point (wait for frame end before button press)

---

### 6. 7-Segment Character Decoder

#### Current Implementation
```cpp
// Comprehensive lookup table (40+ patterns)
switch (LCD_character) {
    case B0000000: return " ";
    case B1111110: return "0";
    case B0110000: return "1";
    // ... many more cases
}
```

**Strengths:**
- Very comprehensive
- All necessary digits and letters

**Limitation:**
- No fallback for unknown patterns beyond returning "-"

#### Reference Implementation
```cpp
// Separate functions for digits vs error characters
static int8_t decode_7seg(uint8_t seg) {
    // Digits 0-9 only, returns -1 for unknown
    const std::array<std::pair<uint8_t, int8_t>, 10> digits = {
        {{0b1111110, 0}, {0b0110000, 1}, /* ... */}
    };
    // Returns -1 for non-digits (error codes)
}

static char decode_7seg_char(uint8_t seg) {
    // Error characters: L, F, Y, d, r, S, n
    const std::array<std::pair<uint8_t, char>, 7> letters = {
        {{0b0001110, 'L'}, {0b1000111, 'F'}, /* ... */}
    };
    
    // Fallback: try reversed bit order (for wiring issues)
    uint8_t rev = 0;
    for (int i = 0; i < 7; ++i) 
        rev |= ((seg >> i) & 0x1) << (6 - i);
    for (auto &p : letters) 
        if (rev == p.first) return p.second;
    
    return '\0';  // Unknown
}
```

**Advantages:**
- Separate digit vs error character decoding
- Reversed bit order fallback (catches wiring issues)
- Returns null for unknown patterns
- More maintainable with structured arrays

**Recommendation:** ⚠️ **CONSIDER** - Current implementation is already good, but add:
- Separate error code character set
- Reversed bit fallback (in case of wiring variations)

---

### 7. Error Code Translation

#### Current Implementation
- **Not implemented** - No error message handling

#### Reference Implementation
```cpp
// Error code to English translation
static const char* translate_error_code(const std::string &code) {
    static const std::map<std::string, const char*> translations = {
        {"Pr", "Priming"},
        {"dr", "Dry Heater"},
        {"ICE", "Ice Detection"},
        {"FLO", "Flow Error"},
        {"OH", "Overheating"},
        // ... more error codes
    };
    auto it = translations.find(code);
    return it != translations.end() ? it->second : nullptr;
}
```

**Benefits:**
- User-friendly error messages
- Reduces technical support confusion
- Can be exposed via MQTT/Home Assistant

**Recommendation:** ✅ **ADOPT** - Add error translation table for user-facing messages

---

### 8. Temperature Detection Logic

#### Current Implementation
```cpp
// Simple: if first digit is space, read as temperature
if (LCD_segment_1 == 0) {
    float Temperature = (10 * LCD_display_2.toInt() + LCD_display_3.toInt());
    waterTemperature = Temperature;
}
```

#### Reference Implementation
```cpp
// More robust with zero detection
bool is_zero = (p2 == 0x00 && p3 == 0x00);

// Check for zero display stability (not temperature "00")
if (is_zero && stable_zero >= STABLE_THRESHOLD) {
    // Display is blank, not showing temperature
    return;
}

int8_t digit2 = decode_7seg(p2);
int8_t digit3 = decode_7seg(p3);

// Only decode if both digits are valid
if (!is_zero && digit2 >= 0 && digit3 >= 0) {
    int temp = decode_temp(p1, digit2, digit3);  // Handle p1 hundreds bit
}
```

**Advantages:**
- Distinguishes between "00" (blank) vs "00" (temperature)
- Handles hundreds digit from p1 (for Fahrenheit)
- Stability filtering prevents transient reads

**Recommendation:** ✅ **ADOPT** - More robust temperature detection

---

### 9. ISR Design & Safety

#### Current Implementation
```cpp
ICACHE_RAM_ATTR void BalboaVL100_Interface::clockPinInterrupt() {
    if (!displayDataBufferReady) {
        if ((micros() - clockInterruptTime) >= durationNewCycle) {
            clockBitCounter = 0;
            dataIndex = 0;
            displayDataBufferReady = false;
        }
        
        // Read data
        if (digitalRead(clockPin) == HIGH) {
            displayDataBuffer[dataIndex] = digitalRead(displayPin);
            dataIndex++;
        }
    }
}
```

#### Reference Implementation (ESP32)
```cpp
void IRAM_ATTR handle_isr() {
    portENTER_CRITICAL_ISR(&spinlock_);
    
    // Cycle detection using CPU cycle count (no esp_timer calls)
    uint32_t now_ccount = xthal_get_ccount();
    if ((now_ccount - last_clock_ccount) > CYCLE_THRESHOLD) {
        bitCounter = 0;
    }
    last_clock_ccount = now_ccount;
    
    portEXIT_CRITICAL_ISR(&spinlock_);
    
    // Sample with delay outside critical section
    uint32_t start = xthal_get_ccount();
    while ((xthal_get_ccount() - start) < SAMPLE_DELAY_CYCLES) {
        asm volatile("nop");
    }
    
    portENTER_CRITICAL_ISR(&spinlock_);
    bool bit = gpio_get_level((gpio_num_t)DATA_PIN);
    shift_reg = (shift_reg << 1) | bit;
    bit_count++;
    portEXIT_CRITICAL_ISR(&spinlock_);
}
```

**Advantages (ESP32-specific):**
- Spinlock prevents data races
- CPU cycle count more accurate than micros()
- Sampling delay allows signal settling
- Minimizes critical section duration

**For ESP8266:**
- Your ICACHE_RAM_ATTR approach is correct
- Consider volatile access for shared variables
- Your current approach is adequate

**Recommendation:** ✅ **MAINTAIN** - Your ESP8266 approach is fine, but consider if upgrading to ESP32 for future projects

---

### 10. Home Assistant Integration

#### Current Implementation
- Basic WiFi + Web server
- No MQTT or Home Assistant integration
- HTML page only

#### Reference Implementation
- **Full esphome integration** with 15+ sensors/buttons
- **MQTT topics** for temperature, modes, error codes
- **Binary sensors** for heater, pump, light status
- **Button entities** for WARM, COOL, LIGHTS, JETS
- **Lovelace custom card** with professional UI
- **Automatic discovery** via Home Assistant

**Benefits:**
- Control spa from Home Assistant UI
- Automation capabilities (e.g., set temp at specific time)
- Mobile app support
- History and statistics
- Voice control integration

**Recommendation:** ⚠️ **FUTURE GOAL** - Consider esphome migration for this level of integration, or implement MQTT bridge to Home Assistant

---

## Integration Roadmap

### Priority 1 (Critical - Signal Integrity)
- [x] Adopt shift register approach for frame assembly
- [x] Implement frame validation with checksum
- [x] Add stability filtering (3-frame threshold)
- [x] Improve temperature detection logic
- [x] Add heater hysteresis logic

### Priority 2 (Important - User Experience)
- [ ] Implement error code translation
- [ ] Add boot-time initialization sequence
- [ ] Improve 7-segment decoder with fallbacks
- [ ] Add frame gap detection improvements

### Priority 3 (Nice to Have - Integration)
- [ ] MQTT bridge implementation
- [ ] Home Assistant discovery protocol
- [ ] Custom Lovelace card (JavaScript)
- [ ] Energy monitoring & statistics

### Priority 4 (Future - Platform Migration)
- [ ] Evaluate ESP32 migration
- [ ] esphome integration
- [ ] Multi-spa support
- [ ] Cloud synchronization

---

## File-by-File Integration Plan

### 1. Balboa_VL260_Interface.h/cpp

**Changes Needed:**
```cpp
// Add to header
struct VL260_DisplayState {
    // ... existing ...
    std::string error_code;           // New: error code detection
    bool frame_valid;                 // New: checksum validation
    uint8_t frame_stability;          // New: stability counter
};

// Add constants
static constexpr uint8_t STABLE_THRESHOLD = 3;
static constexpr uint8_t CHECKSUM_MASK = 0x4B;
static constexpr uint8_t CHECKSUM_VAL = 0x00;
static constexpr uint32_t HEATER_OFF_TIMEOUT_MS = 500;

// New methods
void decodeErrorCode();
bool validateFrame();
void updateHeaterHysteresis();
```

### 2. Signal Processing Pipeline

```cpp
// Current flow:
clockISR() → bitCounter → frameReady → decodeFrame()

// New flow:
clockISR() → shift_reg → frameReady 
    → validateFrame() ✅ NEW
    → decodeFrame()
        → extract p1, p2, p3, p4
        → decode_7seg(p2, p3)
        → decode_temp(p1, p2, p3)
        → decodeErrorCode() ✅ NEW
        → updateStability() ✅ NEW
    → updateHeaterHysteresis() ✅ NEW
    → publishState()
```

### 3. Configuration Updates

**Add to config.h:**
```cpp
// Frame validation
#define FRAME_CHECKSUM_ENABLED 1

// Stability filtering
#define STABLE_THRESHOLD 3

// Heater hysteresis (milliseconds)
#define HEATER_OFF_TIMEOUT_MS 500

// Boot initialization
#define BOOT_PRESS_COOL_DELAY_MS 1500
```

---

## Code Snippets for Integration

### A. Frame Validation Function
```cpp
bool BalboaVL260_Interface::validateFrame(uint32_t raw_frame) {
    uint8_t p1 = (raw_frame >> 17) & 0x7F;
    uint8_t p4 = raw_frame & 0x7;
    
    // Check p1 checksum bits (6, 3, 1, 0 must be LOW)
    const uint8_t mask = 0x4B;  // 0b1001011
    if ((p1 & mask) != 0x00) return false;
    
    // Check p4 LSB (status checksum bit, must be LOW)
    if ((p4 & 0x1) != 0) return false;
    
    return true;
}
```

### B. Stability Filtering
```cpp
bool BalboaVL260_Interface::updateStability(int16_t candidate) {
    if (candidate == last_candidate) {
        if (stability_counter < 255) stability_counter++;
    } else {
        last_candidate = candidate;
        stability_counter = 1;
    }
    
    bool is_stable = (stability_counter >= STABLE_THRESHOLD);
    return is_stable;
}
```

### C. Heater Hysteresis
```cpp
void BalboaVL260_Interface::updateHeaterHysteresis(bool current_bit) {
    if (current_bit) {
        // Heater bit is HIGH - turn on immediately
        heater_status = true;
        heater_off_time = 0;
    } else {
        // Heater bit is LOW
        if (heater_status == true) {
            // Was on, now seeing off
            if (heater_off_time == 0) {
                heater_off_time = millis();
            }
            
            if ((millis() - heater_off_time) >= HEATER_OFF_TIMEOUT_MS) {
                heater_status = false;
                heater_off_time = 0;
            }
        }
    }
}
```

---

## Comparison Table

| Feature | Your Project | Reference | Recommendation |
|---------|---|---|---|
| Platform | ESP8266 | ESP32 | Keep ESP8266 |
| Signal Assembly | Bit array | Shift register | **Adopt shift** |
| Frame Validation | None | Checksum | **Add validation** |
| Stability Filter | Single frame | 3-frame threshold | **Adopt 3-frame** |
| Temperature Logic | Simple | Robust (p1 handling) | **Improve** |
| Heater Handling | Direct bit | Hysteresis (500ms) | **Adopt hysteresis** |
| Error Codes | Not decoded | Translated to text | **Add translation** |
| 7-Seg Decoder | Comprehensive | Extended + fallback | **Add fallback** |
| Home Assistant | Web only | Full esphome | **Future goal** |
| Button Control | Basic GPIO | Frame-synchronized | **Maintain** |
| ISR Safety | ICACHE_RAM | Spinlock | **Adequate for ESP8266** |

---

## Next Steps

1. **Immediate:** Review and validate the signal protocol interpretation
2. **Short-term:** Implement Priority 1 improvements (frame validation, stability, hysteresis)
3. **Medium-term:** Add error code handling and improved decoders
4. **Long-term:** Evaluate Home Assistant integration path

---

**Document Generated:** 2026-01-31  
**Analysis Status:** Complete  
**Integration Difficulty:** Medium (mainly signal processing improvements)  
**Estimated Effort:** 4-6 hours for Priority 1 items

