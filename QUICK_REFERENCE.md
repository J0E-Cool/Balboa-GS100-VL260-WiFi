# Quick Reference: Key Integration Points

**Date:** 2026-02-01  
**Status:** Phase 11 Complete - All features documented, dual-paradigm framework established

---

## Dual Control Paradigm Overview

**All spa features support BOTH operating paradigms:**

| Paradigm | User Initiates | Control Method | Real-Time | Requires Network |
|----------|---|---|---|---|
| **Passive Monitoring** | At spa panel | User presses buttons | ✅ Every 2.4ms | No (local only) |
| **Remote Control** | Via App/Home Assistant | API/MQTT command | ⚠️ 500ms-3s | Yes (WiFi required) |

**Example:** User can adjust temp at spa panel (monitored in HA) AND Home Assistant can auto-adjust at scheduled times.

---

## Complete Feature Matrix

### ✅ Fully Documented (Phase 1-11)

| Feature | Passive Monitoring | Remote Control | Boot Seq | Status |
|---------|---|---|---|---|
| **Temperature** | ✅ FE-008 | ✅ FC-001 | - | Complete |
| **Light** | ✅ FE-009 | ✅ FB-006 | - | Complete |
| **Jets Pump** | ✅ FE-010 | ✅ FB-007 | - | Complete |
| **Mode Cycling** | ✅ FE-011 | ✅ FB-004 | - | Complete |
| **Heater** | ✅ FE-012 | ❌ N/A (status only) | - | Complete |
| **Boot Sequence** | - | - | ✅ FA-005 | Complete |
| **Error Codes** | ✅ FE-005 | ❌ N/A (read-only) | - | Complete |

---

## Feature Details by Category

### Temperature Control

#### Scenario 1: User-Initiated Monitoring (FE-008)
```
When: User adjusts temperature at spa display
How:  System passively detects and publishes changes
APIs: isInSetMode(), getTargetTemperature(), getTemperature()
```

#### Scenario 2: Remote Temperature Setting (FC-001)
```
When: External command via App/Home Assistant
How:  System auto-reads current, calculates, sends buttons
APIs: setTemperature(targetTemp), getTemperature()
```

### Light Control (New - Phase 11)

#### Scenario 1: User-Initiated Monitoring (FE-009)
```
When: User presses Light button at spa display
How:  System detects toggle state (on ↔ off)
APIs: lightOn(), monitors for 4-hour auto-timeout
```

#### Scenario 2: Remote Light Control (FB-006)
```
When: External command "toggle light" via API
How:  System executes pressLight() button press
APIs: pressLight()
```

### Jets Pump Control (New - Phase 11)

#### Scenario 1: User-Initiated Monitoring (FE-010)
```
When: User presses Jets button at spa display
How:  System detects pump state (on/off, can't distinguish speed)
APIs: jetsOn(), monitors for 2-hour auto-timeout
Limitation: Speed detection not available (on/off only)
```

#### Scenario 2: Remote Jets Control (FB-007)
```
When: External command "cycle pump" via API
How:  System executes pressJets() button press (cycles speeds)
APIs: pressJets(), minimum 500ms between presses
```

### Mode Cycling (New monitoring - Phase 11)

#### Scenario 1: User-Initiated Monitoring (FE-011)
```
When: User presses Warm+Light buttons at spa display
How:  System detects mode change (Eco/Standard/Sleep)
APIs: getSpaMode(), stores transition history
```

#### Scenario 2: Remote Mode Control (FB-004)
```
When: External command "change mode" via API
How:  System executes changeMode() sequence
APIs: changeMode()
```

### Heater Monitoring (New - Phase 11)

#### Scenario: Status Only (FE-012) - No Remote Control
```
When: Heater turns on/off
How:  System detects and monitors (passive)
APIs: heaterOn()
Note: Read-only, no remote control for safety
```

### System Boot Sequence (New - Phase 11)

#### FA-005: Boot & Initialization Sequence Recognition
```
Phase 1: SSID display (software version validation)
Phase 2: Heater config display ("24" or "12")
Phase 3: Priming mode indicator (if applicable)
Phase 4: Normal operation begins

APIs: getSystemInfo(), getHeaterConfig(), isSystemReady()
```

---

## Implementation Status - What's Left

### ✅ Already Implemented
- Frame validation & stability filtering
- 7-segment character mapping (56 chars)
- Temperature monitoring (both scenarios)
- Mode cycling control
- Button press simulation

### ⏳ Needs Implementation
- Light control & monitoring (FB-006, FE-009)
- Jets pump control & monitoring (FB-007, FE-010)
- Mode monitoring enhancement (FE-011)
- Heater monitoring (FE-012)
- Boot sequence detection (FA-005)

---

## Code Implementation Priority

| Priority | Feature | Requirement | Effort | Value |
|---|---|---|---|---|
| 1 | **Light** | FB-006 + FE-009 | Low | High |
| 2 | **Jets** | FB-007 + FE-010 | Low | High |
| 3 | **Boot Seq** | FA-005 | Medium | Medium |
| 4 | **Mode Monitor** | FE-011 | Low | Medium |
| 5 | **Heater Monitor** | FE-012 | Low | Medium |

---

## Quick API Reference

### Query APIs (Read-Only)
```cpp
// Temperature
float getTemperature()           // Current water temp
float getTargetTemperature()    // Set temperature

// Light
bool lightOn()                   // Light state

// Jets
bool jetsOn()                    // Pump running (any speed)

// Mode & System
SpaMode getSpaMode()             // Current mode
bool heaterOn()                  // Heater active
String getStatusMessage()        // Error codes

// Boot sequence
bool isSystemReady()             // Boot complete
String getSystemInfo()           // SSID version info
String getHeaterConfig()         // "240V" or "120V"
```

### Control APIs (Execute Commands)
```cpp
// Temperature
void setTemperature(int targetTemp)

// Light
void pressLight()                // Toggle light

// Jets
void pressJets()                 // Cycle pump speed

// Mode
void changeMode()                // Cycle: Eco→Standard→Sleep→Eco

// Individual buttons
void pressWarm()
void pressCool()
```

---

## When to Use Each Paradigm

| Use Case | Paradigm | Why |
|----------|----------|-----|
| "Monitor spa temperature in Home Assistant" | Passive | Real-time, no network needed |
| "Set spa to 39°C at 6 PM daily" | Remote | Automation, scheduled |
| "Check if light is on" | Passive | Real-time status |
| "Turn on light from mobile app" | Remote | Remote access |
| "Alert if jets running >30 min" | Passive | Rule-based monitoring |
| "Emergency stop pump" | Remote | Immediate action |
| "See what user is doing at spa" | Passive | Live tracking |
| "Prevent overheating at night" | Remote | Automated protection |

---

## Feature Status

### ✅ Fully Documented (Phase 1-11)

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

