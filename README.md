# Balboa-GS100 / VL260 WiFi Control System

An Arduino/ESP8266 library to directly interface with Balboa spa controllers (GS100, VL260) with WiFi remote control and Home Assistant integration.

**Status:** Phase 11 Complete - All features documented, ready for Phase 12 implementation  
**Platform:** ESP8266 (Wemos D1 mini), Arduino Framework  

---

## 🎯 Project Overview

This system enables **WiFi-based remote control and monitoring** of Balboa spa controllers using an ESP8266 microcontroller. It captures real-time display signals from the spa controller and provides:

### ✅ Current Capabilities

| Feature | Capability | Status |
|---------|-----------|--------|
| **Display Monitoring** | Real-time temperature, mode, status reading | ✅ Implemented |
| **Temperature Control** | Set water temperature remotely OR monitor user adjustments | ✅ Implemented |
| **Mode Control** | Cycle through Eco/Standard/Sleep modes | ✅ Implemented |
| **Error Detection** | Recognize 11 error/status codes (HH, OH, SA, etc.) | ✅ Implemented |
| **Boot Sequence** | Detect power-up and system initialization | ⏳ Phase 12.5 |
| **Light Control** | Toggle spa light remotely OR monitor user control | ⏳ Phase 12.1 |
| **Pump Control** | Cycle pump speeds remotely OR monitor user control | ⏳ Phase 12.2 |
| **Heater Monitoring** | Track heater status and heating duration | ⏳ Phase 12.4 |

### 🎛️ Dual Operating Paradigms

**All features support two independent control methods:**

1. **Passive Monitoring** - Monitor what user does at spa display
   - Real-time updates to Home Assistant
   - No network dependency
   - Sub-millisecond latency (~2.4ms per frame)

2. **Remote Control** - Control spa from Home Assistant/App
   - Automated temperature scheduling
   - Multi-device synchronization
   - Requires WiFi connectivity

---

## 📋 Functional Features

### Remote Control APIs
```cpp
// Temperature
void setTemperature(int targetTemp)    // Set water temperature
void pressWarm()                       // Temperature up
void pressCool()                       // Temperature down

// Light (Phase 12.1)
void pressLight()                      // Toggle light on/off

// Pump (Phase 12.2)
void pressJets()                       // Cycle pump speeds

// Mode
void changeMode()                      // Cycle operating modes
```

### Status Monitoring APIs
```cpp
// Query current state
float getTemperature()                 // Current water temperature
float getTargetTemperature()           // Set temperature
bool isInSetMode()                     // User adjusting temperature
SpaMode getSpaMode()                   // Current mode
String getStatusMessage()              // Error codes
String getStatusMeaning()              // Human-readable errors

// (Phase 12 additions)
bool lightOn()                         // Light state
bool jetsOn()                          // Pump running
bool heaterOn()                        // Heater active
bool isSystemReady()                   // Boot complete
String getSystemInfo()                 // Software version
String getHeaterConfig()               // "240V" or "120V"
```

---

## 🔌 Hardware Setup

### RJ45 Connector Pinout

| PIN | Description | ESP8266 Pin | Direction |
|-----|-------------|-------------|-----------|
| 1 | 5V DC | - | Power In |
| 2 | Button Warm | D1 (GPIO5) | Output (Push) |
| 3 | Button Light | D4 (GPIO2) | Output (Push) |
| 4 | GND | GND | Ground |
| 5 | Display Data | D6 (GPIO12) | Input |
| 6 | Clock | D5 (GPIO14) | Input (INT) |
| 7 | Button Jets | D3 (GPIO0) | Output (Push) |
| 8 | Button Cool | D2 (GPIO4) | Output (Push) |

### Wemos D1 Mini Pin Map
```
Wemos D1 Mini (ESP8266)
├── D5 (GPIO14) → Clock Input (10 kHz)
├── D6 (GPIO12) → Data Input (serial)
├── D1 (GPIO5)  → Warm Button (active low)
├── D2 (GPIO4)  → Cool Button (active low)
├── D3 (GPIO0)  → Jets Button (active low)
└── D4 (GPIO2)  → Light Button (active low)
```

---

## 📚 Documentation

| Document | Purpose | Content |
|----------|---------|---------|
| **FUNCTIONAL_SPECIFICATION.md** | Complete requirements | All features, constraints, APIs |
| **SESSION_CONTEXT.md** | Development log | Implementation phases, architecture |
| **QUICK_REFERENCE.md** | Quick guide | Feature matrix, API reference, use cases |
| **IMPLEMENTATION_GUIDE.md** | API documentation | Class methods, parameters, return types |
| **IMPLEMENTATION_STEPS.md** | Implementation roadmap | Phase 12 tasks, testing checklist |

---

## 🚀 Getting Started

### Installation
1. Clone repository: `git clone <repo>`
2. Copy `src/config.h.example` to `src/config.h`
3. Edit `src/config.h` with your WiFi credentials
4. Build with PlatformIO: `platformio run`
5. Upload to Wemos D1 mini: `platformio run --target upload`

---

## 📊 Implementation Status (Phase 11)

### ✅ Implemented & Tested
- Frame validation & checksum
- Stability filtering (3-frame threshold)
- Heater hysteresis (500ms debounce)
- 7-segment character decoding (56 patterns)
- Temperature monitoring (passive & remote)
- Mode detection & control
- Status message decoding (11 error codes)

### ⏳ Phase 12 - Ready for Implementation
1. **Light Control** (Priority 1, ~2 hours)
2. **Jets Pump Control** (Priority 2, ~2 hours)
3. **Mode Monitoring** (Priority 3, ~1 hour)
4. **Heater Monitoring** (Priority 4, ~1 hour)
5. **Boot Sequence Detection** (Priority 5, ~4-6 hours)

**Total Phase 12 Effort:** ~12-14 hours

---

## 📄 License & Credits

**Original Project:** Balboa-GS100 (J0E-Cool)  
**Reference Implementation:** VL260 topside (kgstorm)  
**Current Development:** Feature enhancement and WiFi integration  
