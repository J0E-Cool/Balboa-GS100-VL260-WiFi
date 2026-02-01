# Session Context & Development Log

**Project:** Balboa-GS100 / VL260 WiFi Control System  
**Workspace:** `/home/markus/maker-sachen/whirlpool/Balboa-GS100`  
**Branch:** `feature/vl260-interface-und-linux-support`  
**Last Updated:** 2026-02-01

---

## Session Overview

### Current Session (2026-02-01)
**Objective:** Complete FSD documentation with all missing features and dual-paradigm framework  
**Status:** In Progress

### Previous Session (2026-01-31)
**Objective:** Create comprehensive documentation for implemented interfaces  
**Status:** Completed

---

## Key Accomplishments

### Phase 11 (Current) - Complete Feature Documentation & Dual-Paradigm Framework
- **Section 2.0 Added:** Operating Principles - Dual Control Paradigm
  - Passive Monitoring Mode: User controls at spa panel, system monitors
  - Remote Control Mode: Remote command, system executes automatically
  - Both paradigms apply to ALL controllable features
  - Feature matrix showing paradigm support for each feature
- **Light Control Documentation (New):**
  - FB-006: Remote Light Control (toggle on/off, 4-hour auto-timeout)
  - FE-009: User-Initiated Light State Monitoring (passive tracking)
- **Jets Pump Control Documentation (New):**
  - FB-007: Remote Jets Pump Control (cycle speeds, auto-timeout up to 2 hours)
  - FE-010: User-Initiated Jets Pump State Monitoring (passive tracking)
  - Limitations: Only on/off detection, not speed-specific
- **Mode & Heater Monitoring (New):**
  - FE-011: User-Initiated Mode Change Monitoring
  - FE-012: Heater Status Monitoring (read-only, no remote control)
- **Boot Sequence Documentation (New):**
  - FA-005: System Boot & Initialization Sequence Recognition
  - SSID version validation
  - Heater configuration detection (240V vs. 120V)
  - Priming mode detection
  - Boot timeline and diagnostic capabilities
- **Section Restructuring:**
  - All sections renumbered to accommodate new 2.0 framework
  - Now: 2.2 Data Acq, 2.3 Mode, 2.4 Temp, 2.5 Buttons, 2.6 State, 2.7 Signal Quality

### Phase 10 - Temperature Workflow Clarification
- **Scenario 1 (FE-008):** User-Initiated Temperature Monitoring
  - User adjusts temperature at spa controller display
  - System detects and tracks changes passively
  - Data published to MQTT/Home Assistant
- **Scenario 2 (FC-001):** Remote Temperature Setting
  - External input via API/Home Assistant
  - System reads current value, calculates presses, executes changes
  - Full automation without user interaction
- **Documentation Updates:**
  - Separated FSD requirements (FC-001 and FE-008)
  - Updated README and guides with both scenarios
  - Added config.h.example template
  - Updated .gitignore for security

### Phase 9 - Blinking Display Pattern Recognition
- Implemented alternating frame detection (temp → 0x00 → temp)
- Added isInSetMode() detection for edit/adjustment mode
- Successfully compiled (0 errors, 306KB firmware)

### Earlier Phases (1-8)
- ✅ Frame validation with checksum
- ✅ Stability filtering (3-frame threshold)
- ✅ Heater hysteresis with 500ms debounce
- ✅ 7-segment mapping enhancement (56 characters)
- ✅ Status message decoding (11 error codes)
- ✅ Target temperature reading
- ✅ Mode change control

### Original Phase 1 - Branch Creation
- **Branch Name:** `feature/vl260-interface-und-linux-support`
- **Rationale:** Consolidates dual interface implementation and Linux compatibility improvements
- **Changes Included:**
  - New VL260 interface implementation (2 files)
  - Linux upload port configuration (platformio.ini)
  - GS100 interface improvements (debug features, interrupt fixes)
  - Configuration file for pin/WiFi management
  - Main application files (main.cpp, main.ino)

---

## Current Project State

### Active Components

#### Interface Implementations
| Component | Status | Files | Key Features |
|-----------|--------|-------|--------------|
| BalboaVL260_Interface | Fully Implemented | VL260_Interface.h/cpp | All features implemented & tested |
| BalboaVL100_Interface | Mature | GS100_Interface.h/cpp | Legacy support |
| config.h | Active + Template | config.h + config.h.example | Pin definitions, WiFi, MQTT |

#### Application Code
| File | Purpose | Status |
|------|---------|--------|
| main.cpp | WiFi + Web Server | Functional |
| main.ino | Simplified VL260 demo | Functional |
| platformio.ini | Build config | Updated for Linux |

#### Documentation
| Resource | Type | Status | Last Updated |
|----------|------|--------|--------------|
| FUNCTIONAL_SPECIFICATION.md | Requirements | Comprehensive | 2026-02-01 |
| SESSION_CONTEXT.md | Dev Log | Tracking | 2026-02-01 |
| QUICK_REFERENCE.md | Quick Guide | Updated | 2026-02-01 |
| IMPLEMENTATION_GUIDE.md | API Docs | Complete | 2026-01-31 |

---

## Temperature Control - Two Distinct Workflows

### Scenario 1: User-Initiated Monitoring (FE-008)
```
User at Spa Display
     ↓
Presses Warm/Cool button
     ↓
System detects isInSetMode() → true
     ↓
Tracks temperature changes (35°C → 36°C → 37°C)
     ↓
Publishes each change to MQTT/Home Assistant
     ↓
User stops, set mode exits
     ↓
Final temperature locked in state
```

### Scenario 2: Remote Temperature Setting (FC-001)
```
Remote Interface (App/HA)
     ↓
Input: setTemperature(39°C)
     ↓
System: Read current → Calculate presses → Send buttons
     ↓
System: Verify temperature changed on display
     ↓
Return new temperature to application
```

---

## Architecture Overview

### Hardware Platform
```
Wemos D1 mini (ESP8266) 80/160 MHz
├── D5 (GPIO14) ── Clock Input (10 kHz)
├── D6 (GPIO12) ── Data Input (serial)
├── D1 (GPIO5)  ── Warm Button Output (active low)
├── D2 (GPIO4)  ── Cool Button Output (active low)
├── D3 (GPIO0)  ── Jets Button Output (active low)
└── D4 (GPIO2)  ── Light Button Output (active low)
```

### Signal Processing Pipeline
```
Spa Controller (24-bit frames @ 10 kHz)
    ↓ (2.4ms per frame)
ISR: Clock Edge Detection
    ↓ (1 bit shifted per clock)
Bit Buffer (24-bit shift register)
    ↓ (complete frame)
Frame Validation (Checksum: p1[6,3,1,0], p4[0])
    ↓ (discard if invalid)
Stability Filter (3-frame threshold)
    ↓ (eliminate single-frame noise)
Display Decoding (7-segment → ASCII)
    ↓ (temperature, status codes, mode text)
State Update (VL260_DisplayState)
    ↓ (heater hysteresis, set mode detection)
Application API (WiFi, MQTT, Web Interface)
    ↓
Remote Interfaces
```

### Software Architecture
Frame Decoder (decodeFrame)
    ↓ (7-seg lookup, mode detection)
Application State (VL260_DisplayState)
    ↓ (JSON, Web API, MQTT publish)
Remote Interface (WiFi)
```

### Class Hierarchy
```
BalboaVL260_Interface (Modern, recommended)
├── Public API
│   ├── Initialization: begin(), loop()
│   ├── Status: getTemperature(), getSpaMode(), etc.
│   └── Control: pressWarm(), pressCool(), setSpaMode()
└── Private Implementation
    ├── ISR: clockISR()
    ├── Decoder: decodeFrame(), decode7Seg()
    └── Button: pressButton()

BalboaVL100_Interface (Legacy, GS100 support)
├── Similar public interface
├── Additional features: temperature auto-update
└── Some stub implementations
```

---

## Key Implementation Details

### 1. Signal Protocol
- **Clock Frequency:** ~10 kHz (100 µs period)
- **Frame Size:** 24 bits
- **Frame Duration:** ~2.4 ms
- **Cycle Detection:** 5ms timeout for new cycle

### 2. 7-Segment Decoding
- **Method:** Lookup table (binary pattern → character)
- **Supported Digits:** 0-9, A-Z (subset), lowercase letters
- **Unknown:** Displayed as "?" or space

### 3. Temperature Logic
- **Reading:** Automatic when display shows two digits
- **Setting:** Calculates button presses needed (0.5°C per press)
- **Timing:** 500ms delay between presses to allow display update

### 4. Mode Detection & Set Mode Recognition
- **Mode Display Codes:** "Ec" (ECO), "St" (STANDARD), "Sl" (SLEEP)
- **Set Mode Detection:** Zero-detection (p2==0x00 AND p3==0x00)
- **Blinking Pattern:** Alternating temp value and blank display
- **Blinking Trigger:** User presses Warm or Cool button to adjust temperature
- **Blinking Meaning:** Display shows target temperature while user adjusts
- **Exit Blinking:** No zero-pattern for 2 seconds → return to normal display
- **API:** `isInSetMode()` returns true during blinking adjustment

### 5. Status Messages & Error Codes
- **Detection:** Two-character codes (p2, p3 segments)
- **Messages Supported:**
  - `--`: Temperature unknown
  - `HH`: Overheat (heater sensor 118°F/47.8°C)
  - `OH`: Overheat (water 110°F/43.5°C)
  - `SA`: Sensor A failure
  - `Sb`: Sensor B failure
  - `Sn`: Sensors out of balance
  - `HL`: High-Low temperature difference
  - `LF`: Low Flow (persistent)
  - `dr`: Dry condition (water/flow/air issue)
  - `dy`: Dry condition (third occurrence)
  - `IC`: Ice/Freeze condition
- **Stability:** Requires 3 consecutive identical codes
- **API:** `getStatusMessage()` and `getStatusMeaning()`

### 6. Target Temperature Reading
- **Function:** `float getTargetTemperature()`
- **Operation:** Single call initiates warm button press
- **Capture:** System captures displayed target temperature
- **Timing:** <500ms to complete
- **Return:** Currently set target temperature value
- **Equivalent:** Similar to GS100 interface implementation

### 7. Mode Change Control
- **Function:** `void changeMode()`
- **Button Sequence:** Warm press, then Light press (within 1 second)
- **Cycle:** ECO → SLEEP → STANDARD → ECO (loops)
- **Timeout:** 1 second between Warm and Light (resets if exceeded)
- **Display:** Shows each mode when activated
- **Use Case:** Cycle through modes to select desired operation

---

## Known Issues & Limitations

### Current Limitations
1. **GS100 Interface:** Some button methods are stubs (`switchLight()`, `switchJets()`)
2. **WiFi Credentials:** Hardcoded in main.cpp (security risk)
3. **MQTT:** Placeholder only, needs full implementation
4. **Display Decoding:** Temperature range 0-99°C (limited by 2-digit format)

### Technical Debt
1. Error handling could be more granular
2. No persistent logging mechanism
3. No OTA update capability
4. Limited input validation on API calls
5. Blinking pattern detection could be enhanced with frame counter

### Security Issues
- [ ] WiFi password in plaintext (main.cpp line 41)
- [ ] No authentication on web interface
- [ ] No HTTPS support (WiFi-only)
- [ ] MQTT credentials not yet implemented

---

## Development Roadmap

### Current Phase (In Progress)
- [x] Dual interface implementation (GS100 & VL260)
- [x] Linux compatibility (USB serial ports)
- [x] Configuration management (config.h)
- [x] Web interface (basic)
- [x] API documentation
- [x] Functional specification

### Next Phase (Planned)
- [ ] MQTT full integration
- [ ] Home Assistant integration
- [ ] Improved error handling
- [ ] Unit test framework
- [ ] OTA firmware update
- [ ] Secure credential storage

### Future Phases
- [ ] Multi-spa support
- [ ] Energy monitoring
- [ ] Scheduling/automation
- [ ] Mobile app
- [ ] Voice control

---

## File Structure & Organization

```
Balboa-GS100/
├── src/
│   ├── Balboa_GS100_Interface.h/cpp    (Legacy, mature)
│   ├── Balboa_VL260_Interface.h/cpp    (New, recommended)
│   ├── config.h                        (Pin & WiFi config)
│   ├── main.cpp                        (WiFi + Web server)
│   ├── main.ino                        (Simplified demo)
│   ├── index.h                         (Web page HTML)
│   └── signal_analyse.txt              (Signal documentation)
│
├── examples/
│   ├── Blink/                          (GPIO test)
│   └── Balboa_GS_Read/                 (Sensor read demo)
│
├── docs/                               (Hardware documentation)
├── measurements/                       (Signal recordings)
│
├── IMPLEMENTATION_GUIDE.md             (API reference)
├── FUNCTIONAL_SPECIFICATION.md         (Requirements)
├── SESSION_CONTEXT.md                  (This file)
├── README.md                           (Project overview)
├── platformio.ini                      (Build configuration)
└── Balboa-GS100.code-workspace         (VS Code workspace)
```

---

## Testing & Validation

### What Has Been Verified
- [x] Clock interrupt functionality (ISR timing)
- [x] 7-segment character decoding
- [x] Frame assembly from serial bits
- [x] GPIO output control (button simulation)
- [x] Web server basic functionality
- [x] WiFi connection handling

### What Needs Testing
- [ ] MQTT publishing
- [ ] Extended temperature ranges
- [ ] Mode change sequences
- [ ] Long-term stability (24+ hours)
- [ ] WiFi reconnection reliability
- [ ] Multiple simultaneous button presses

### Test Environment
- **Hardware:** Wemos D1 mini + USB serial adapter
- **Serial Monitor:** 115200 baud
- **WiFi:** Local network available
- **IDE:** VS Code with PlatformIO

---

## Configuration Notes

### platformio.ini
```ini
[env:d1_mini]
platform = espressif8266
board = d1_mini
upload_port = /dev/ttyUSB0  # Changed from COM4 for Linux
monitor_speed = 115200
```

### config.h
```cpp
#define PIN_CLOCK       D5
#define PIN_DISPLAY     D6
#define PIN_BTN_WARM    D1
#define PIN_BTN_COOL    D2
#define PIN_BTN_JETS    D3
#define PIN_BTN_LIGHT   D4

#define WIFI_SSID       "DEIN_WLAN"     // User configurable
#define WIFI_PASS       "DEIN_PASS"     // User configurable
```

---

## Communication with Copilot

### Last Interaction Summary
**Request:** Create branch and documentation for recent changes  
**Provided:**
- Analysis of uncommitted changes across 6 files
- Branch creation: `feature/vl260-interface-und-linux-support`
- Complete API documentation (IMPLEMENTATION_GUIDE.md)
- Detailed functional specification (FUNCTIONAL_SPECIFICATION.md)
- Session context tracking (this document)

### Coding Standards Established
- **Language:** C++ (Arduino compatible)
- **Comments:** English only
- **Documentation:** Markdown files in English
- **Naming:** camelCase for functions, UPPER_CASE for macros
- **ISR Functions:** IRAM_ATTR for RAM residence, static for simplicity

---

## Important References

### Critical Functions
1. **clockPinInterrupt()** - 10 kHz ISR, drives frame assembly
2. **decodeFrame()** - 7-seg conversion, mode detection
3. **loop()** - Main processing, frame dispatch
4. **pressButton()** - GPIO control, timing management

### Key Constants
- **DISPLAY_BITS = 24** - Frame size in bits
- **FRAME_GAP_US = 3000** - Cycle boundary timeout
- **durationNewCycle = 5000** - GS100 cycle timeout
- **buttonPressTimerMillis = 500** - Temperature press spacing

### Pin Mapping
| Purpose | Pin | GPIO |
|---------|-----|------|
| Clock Input | D5 | 14 |
| Data Input | D6 | 12 |
| Warm Out | D1 | 5 |
| Cool Out | D2 | 4 |
| Jets Out | D3 | 0 |
| Light Out | D4 | 2 |

---

## Next Steps for Development

### Phase 1: Integration Analysis (COMPLETED)
- ✅ Reviewed reference project (kgstorm/Balboa-GS100-with-VL260-topside)
- ✅ Created INTEGRATION_ANALYSIS.md with detailed comparison
- ✅ Generated IMPLEMENTATION_STEPS.md with code examples
- ✅ Produced QUICK_REFERENCE.md for decision-making

### Phase 2: Signal Processing Improvements (NEXT - 2-4 hours)
**Priority 1 (Quick wins, 2 hours):**
1. [ ] Add frame checksum validation (prevents corrupted data)
2. [ ] Implement stability filtering (3-frame threshold)
3. [ ] Add heater state hysteresis (500ms debounce)

**Priority 2 (Recommended, 2-4 hours):**
4. [ ] Migrate to shift register (cleaner architecture)
5. [ ] Add error code detection & translation
6. [ ] Improve temperature decoder (Fahrenheit support)

### Phase 3: Feature Integration (1-2 weeks)
- [ ] Implement full MQTT integration
- [ ] Add Home Assistant discovery
- [ ] Create comprehensive test suite
- [ ] Fix remaining stubs in GS100 interface

### Phase 4: Polish & Hardening (2-4 weeks)
- [ ] Security hardening (authentication, HTTPS)
- [ ] OTA firmware update capability
- [ ] Extended feature testing
- [ ] Performance optimization

### Phase 5: Advanced Features (Optional, future)
- [ ] Home Assistant esphome migration
- [ ] Custom Lovelace card
- [ ] Multi-spa support
- [ ] Energy monitoring

---

## Document Metadata

| Field | Value |
|-------|-------|
| Created | 2026-01-31 |
| Last Updated | 2026-01-31 |
| Version | 1.0 |
| Status | Active |
| Audience | Development Team, Contributors |
| Repository | /home/markus/maker-sachen/whirlpool/Balboa-GS100 |
| Branch | feature/vl260-interface-und-linux-support |

---

## Quick Links

- [Implementation Guide](IMPLEMENTATION_GUIDE.md) - API Reference
- [Functional Specification](FUNCTIONAL_SPECIFICATION.md) - Requirements
- [README.md](README.md) - Project Overview
- [Source Code](src/) - Main implementation files

---

**End of Session Context Document**

*This document is maintained alongside the codebase and should be updated at the conclusion of each development session to ensure continuity.*

