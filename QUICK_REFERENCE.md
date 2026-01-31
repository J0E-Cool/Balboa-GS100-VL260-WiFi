# Quick Reference: Key Integration Points

**Date:** 2026-01-31  
**For:** Quick decision-making on which improvements to prioritize

---

## One-Page Summary

### 🎯 Most Important Adoptions (Do These First)

| # | Feature | Your Status | Issue | Impact | Effort |
|---|---------|------------|-------|--------|--------|
| 1 | **Frame Checksum** | ❌ Missing | Accepts corrupted data | High | Low |
| 2 | **Stability Filter** | ❌ Missing | Noisy updates, WiFi spam | High | Low |
| 3 | **Shift Register** | ❌ Byte array | More complex, error-prone | Medium | Medium |
| 4 | **Heater Hysteresis** | ❌ Missing | Fluttering on/off | High | Low |
| 5 | **Error Codes** | ❌ Missing | No error visibility | Medium | Medium |

**Quick Win:** #1, #2, #4 can be added in <2 hours and improve stability dramatically

---

## Signal Protocol Differences

### Your Current Frame Structure (22-24 bits)
```
Bits 0-21:   Display data (3× 7-segment)
Bit 22:      Lights
Bit 23:      Jets
Bit 24(maybe): Heater?
```

### Reference Project (24 bits, well-documented)
```
Bits 17-23 (p1): Digit 1 [6:5]=hundreds, [2]=heater, [6,3,1,0]=checksum
Bits 10-16 (p2): Digit 2 (7-segment)
Bits  3-9  (p3): Digit 3 (7-segment)
Bits  0-2  (p4): [2]=jets, [1]=light, [0]=checksum
```

**Action:** Your 24-bit frame size is correct. Just need to validate the bit positions match.

---

## Code Changes - 80/20 Rule

### Top 3 Changes for Maximum Benefit (2 hours)

#### Change 1: Add Frame Validation (15 minutes)
```cpp
// In decodeFrame(), add at start:
uint8_t p1 = frame_data[0];
uint8_t p4 = frame_data[3];

if ((p1 & 0x4B) != 0 || (p4 & 0x1) != 0) {
    return;  // Frame invalid
}
```

#### Change 2: Add Stability Counter (30 minutes)
```cpp
// Track consecutive identical values
if (candidate_temp == last_temp) {
    if (++stability < 255) return;  // Wait for 3+ frames
} else {
    last_temp = candidate_temp;
    stability = 0;
}
publish_temperature(last_temp);
```

#### Change 3: Add Heater Debounce (30 minutes)
```cpp
// If heater turns off, wait 500ms before reporting off
if (heater_off == true && heater_was_on) {
    if (millis() - heater_off_time < 500) return;
}
heater_was_on = heater_off;
```

---

## Button Control Improvements

### Your Implementation
✅ Good: Simple, clean interface  
⚠️ Consider: Boot initialization sequence

### Reference Implementation
✅ Better: ESPHome integration  
✅ Better: Frame-synchronized presses  

**Decision:** Your approach is fine for ESP8266. Consider boot-time COOL press if temp reading is unstable.

---

## When to Keep Your Approach

- ✅ **Basic button control** - Your implementation is excellent
- ✅ **WiFi connectivity** - Your setup works well
- ✅ **ISR design** - ICACHE_RAM_ATTR is correct for ESP8266
- ✅ **Web interface** - Good enough for basic control

---

## When to Adopt Reference Approach

- ❌ **No frame validation** → Add checksum check
- ❌ **Single-frame publishing** → Add 3-frame stability
- ❌ **Noisy heater state** → Add 500ms hysteresis
- ❌ **No error detection** → Add error code translation
- ❌ **Simple temperature** → Add Fahrenheit support (p1 handling)

---

## Signal Validation Quick Test

Run this to verify your frame structure:

```cpp
// Add to loop() temporarily for debugging:
void test_frame_structure() {
    // Your current frame (example with temp 38°C)
    uint32_t frame = your_captured_frame;
    
    Serial.printf("Frame: 0x%06X\n", frame);
    
    // Extract parts
    uint8_t p1 = (frame >> 17) & 0x7F;
    uint8_t p2 = (frame >> 10) & 0x7F;
    uint8_t p3 = (frame >> 3) & 0x7F;
    uint8_t p4 = frame & 0x7;
    
    Serial.printf("p1=0x%02X p2=0x%02X p3=0x%02X p4=0x%X\n", p1, p2, p3, p4);
    
    // Check checksum
    bool p1_valid = ((p1 & 0x4B) == 0);
    bool p4_valid = ((p4 & 0x1) == 0);
    
    Serial.printf("p1_checksum=%s p4_checksum=%s\n", 
        p1_valid ? "OK" : "FAIL",
        p4_valid ? "OK" : "FAIL");
}
```

---

## Architecture Comparison

### Your Project Flow
```
GPIO ISR → buffer[] → frameReady=true → decodeFrame() → publish()
```

### Reference Project Flow
```
GPIO ISR → shift_reg → frameReady=true 
  → validateFrame() ✓
  → decodeFrame()
  → updateStability() ✓
  → updateHysteresis() ✓
  → publish()
```

**Key Difference:** Reference validates/filters BEFORE publishing

---

## Platform Considerations

### Why Reference Uses ESP32
- More RAM for buffers
- Better ISR handling with spinlocks
- Native esphome support
- GPIO34/35 are input-only (cleaner design)

### Your ESP8266 Choice
- Adequate performance
- Simpler ecosystem (Arduino IDE)
- Sufficient memory for signal processing
- Good for DIY projects

**Verdict:** ESP8266 is fine. Just adopt best practices for signal handling.

---

## Error Messages You'll See After Changes

### Good Signs (you want these)
```
DEBUG: Frame failed checksum. p1=0x4A (masked=0x0A, expected=0x00)
// Frame rejected properly ✓

DEBUG: Zero display detected (likely mode/error display)
// Temperature validation working ✓

INFO: Heater off for 250ms (debouncing)
// Hysteresis filtering working ✓
```

### Bad Signs (troubleshoot)
```
All frames failing checksum
// → Bit extraction positions wrong
// → Check p1 = (frame >> 17) vs your bit numbering

No temperature updates
// → Stability threshold too high
// → Debug: lower STABLE_THRESHOLD to 1 temporarily

Heater never turns off
// → Hysteresis not implemented
// → Check millis() - heater_off_time logic
```

---

## Git Workflow for Integration

```bash
# Create feature branch
git checkout -b feature/signal-improvements

# Commit 1: Add validation infrastructure
git add src/Balboa_VL260_Interface.h
git commit -m "feat: add frame validation and stability structures"

# Commit 2: Implement validation logic
git add src/Balboa_VL260_Interface.cpp
git commit -m "feat: implement checksum validation and stability filtering"

# Test thoroughly
# If issues: git reset --soft HEAD~1 to undo

# Commit 3: Add heater hysteresis
git add src/Balboa_VL260_Interface.cpp
git commit -m "feat: add heater state hysteresis (500ms debounce)"

# Commit 4: Add error codes
git add src/Balboa_VL260_Interface.cpp
git commit -m "feat: add error code detection and translation"

# Final: merge to main
git checkout main
git merge --ff-only feature/signal-improvements
```

---

## Decision Matrix

### Do I need Frame Validation?
- **Yes if:** You're seeing glitchy temperature readings or WiFi spam
- **Easy because:** Just a bitmask check in decodeFrame()
- **Do it:** Immediately

### Do I need Stability Filtering?
- **Yes if:** Updates are noisy but correct
- **Easy because:** Just counter with threshold
- **Do it:** Before WiFi/MQTT integration

### Do I need Heater Hysteresis?
- **Yes if:** Heater status flickers on/off
- **Easy because:** Single timeout logic
- **Do it:** Yes, this is nearly free improvement

### Do I need Error Codes?
- **Yes if:** You want to display spa errors
- **Moderate because:** Needs lookup table and testing
- **Do it:** After other improvements are stable

### Do I need Shift Register?
- **Yes if:** Current bit assembly has issues
- **Harder because:** Refactor more code
- **Do it:** Optional nice-to-have

---

## Testing Progression

1. **Before changes:** Monitor current output
   ```
   Temperature: 38.0, 38.2, 37.8, 38.0, 38.2, 37.8 (noisy)
   Heater: ON, OFF, ON, OFF (fluttering)
   ```

2. **After validation:** Fewer updates
   ```
   Rejected 23 bad frames out of 1000
   ```

3. **After stability:** Smooth updates
   ```
   Temperature: 38.0, 38.0, 38.0, 38.0 (stable)
   Update rate: 1-2 Hz (not 10+ Hz)
   ```

4. **After hysteresis:** Solid heater state
   ```
   Heater: ON, ON, ON (stays on)
   ```

---

## Conclusion

**Minimum Viable Improvements:** 2 hours
- Frame validation
- Stability filtering
- Heater hysteresis

**Nice to Have:** 2-4 hours
- Shift register refactor
- Error code detection
- Boot initialization

**Can Skip For Now:**
- Complete refactor to esphome (major effort)
- Lovelace custom card (cosmetic)
- Multi-spa support (not needed yet)

---

## Document Status

✅ Analysis Complete  
✅ Integration Plan Ready  
✅ Code Examples Provided  
⏭️ Ready for Implementation

**Next Step:** Pick top 3 improvements, implement one at a time with testing between each.

