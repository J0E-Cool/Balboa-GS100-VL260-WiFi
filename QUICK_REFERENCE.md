# Quick Reference: Key Integration Points

**Date:** 2026-02-01  
**Status:** Updated with temperature workflow scenarios

---

## Temperature Control Workflows

### 🎯 Two Distinct Temperature Scenarios

#### Scenario 1: User-Initiated Monitoring (FE-008)
```
When: User adjusts temperature at spa display
How:  System passively detects and publishes changes
APIs: isInSetMode(), getTargetTemperature(), getTemperature()
```

**Example Timeline:**
```
T0: User presses Warm button at spa (physically)
T0: System detects isInSetMode() = true (blinking detected)
T0-1s: Display shows 35°C → 36°C → 37°C
T0-3s: Each change published to MQTT/Home Assistant
T3s: Set mode timeout, final value locked
```

#### Scenario 2: Remote Temperature Setting (FC-001)
```
When: External command via App/Home Assistant
How:  System auto-reads current, calculates, sends buttons
APIs: setTemperature(targetTemp), getTemperature()
```

**Example Timeline:**
```
T0: Input: setTemperature(39)
T0-0.5s: getTargetTemperature() reads current: 35°C
T0.5-3s: Send 4 Warm presses (35→36→37→38→39)
T3-5s: Verify via getTemperature() confirms 39°C
```

---

## Feature Status

### ✅ Fully Implemented & Tested (Phase 1-10)

| Feature | Requirement | API | Status |
|---------|-------------|-----|--------|
| Frame Validation | FQ-001 | validateFrame() | ✅ Complete |
| Stability Filter | FQ-002 | (internal) | ✅ Complete |
| Heater Hysteresis | FQ-003 | (internal) | ✅ Complete |
| Set Mode Detection | FE-003 | isInSetMode() | ✅ Complete |
| Blinking Pattern | FE-004 | (internal) | ✅ Complete |
| Status Messages | FE-005 | getStatusMessage() | ✅ Complete |
| Target Temp Reading | FE-006 | getTargetTemperature() | ✅ Complete |
| Mode Change | FE-007 | changeMode() | ✅ Complete |
| User Monitoring | FE-008 | isInSetMode() | ✅ Complete |
| Remote Setting | FC-001 | setTemperature() | ✅ Complete |

### Build Status (Latest)
- **Result:** ✅ SUCCESS (0 errors)
- **Firmware:** 306 KB
- **Compile Time:** 2.26 seconds
- **Memory:** RAM 36.1%, Flash 29.3%

---

## Quick Decision Guide

### Should I Use Scenario 1 or 2?

| Use Case | Scenario | Reason |
|----------|----------|--------|
| "I want to monitor temperature changes at the spa" | FE-008 | Passive, real-time tracking |
| "I want to set temperature from Home Assistant" | FC-001 | Automated, full control |
| "I want both" | Both | They're independent, work together |
| "I only want to read current temperature" | FC-002 | Use `getTemperature()` only |

---

## Code Changes - Implementation Status

### Priority 1 (Completed ✅)
```
✅ Frame Validation (checksum)
✅ Stability Filtering (3-frame threshold)
✅ Heater Hysteresis (500ms debounce)
```

### Priority 2 (Completed ✅)
```
✅ Error Code Detection (11 codes)
✅ 7-Segment Mapping (56 characters)
✅ Set Mode Recognition (zero-detection)
```

### Priority 3 (Completed ✅)
```
✅ Temperature Workflows (FE-008, FC-001)
✅ Security (config.h.example, .gitignore)
✅ Documentation (FSD, SESSION_CONTEXT, QUICK_REFERENCE)
```

---

## Button Control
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

