# Balboa-GS100 / VL260 WiFi Control System

An Arduino/ESP8266 library to directly interface with Balboa spa controllers (GS100, VL260) with WiFi remote control and Home Assistant integration.

<img src="https://github.com/J0E-Cool/Balboa-GS100/blob/main/extras/docs/balboa-gs100.jpg" width="400"> <img src="https://github.com/J0E-Cool/Balboa-GS100/blob/main/extras/docs/VL100.jpg" width="400">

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

### Change Detection Callbacks (Phase 12)
```cpp
// Register callbacks that fire when state changes
void onLightStateChanged(std::function<void(bool)> callback);
void onJetsStateChanged(std::function<void(bool)> callback);
void onHeaterStateChanged(std::function<void(bool)> callback);
void onTemperatureChanged(std::function<void(float)> callback);
void onStatusMessageChanged(std::function<void(const String&)> callback);
void onModeChanged(std::function<void(SpaMode)> callback);

// Example usage:
BalboaVL260_Interface spa(CLK, DATA, BTN_WARM, BTN_COOL, BTN_LIGHT, BTN_JETS);
spa.onLightStateChanged([](bool isOn) {
    Serial.println(isOn ? "Light turned ON" : "Light turned OFF");
});
```

### MQTT Publishing Framework (Phase 12)
```cpp
// Enable automatic MQTT publishing on state changes
void enableMQTT(const char* brokerIP, uint16_t port = 1883);
void disableMQTT();
bool isMQTTConnected() const;

// Manual publish for specific states
void publishLightState();
void publishJetsState();
void publishHeaterState();
void publishTemperature();
void publishStatusMessage();
void publishAllStates();  // Publish everything at once

// Example usage:
spa.enableMQTT("192.168.1.100", 1883);
spa.publishAllStates();  // spa/light, spa/jets, spa/heater, spa/temperature, spa/status
```

---

## 🧪 Testing Guide

### Option 1: Virtual Testing on Linux

Run unit tests locally without hardware:

```bash
cd test/
g++ -std=c++11 -o test_runner test_runner.cpp test_frames.cpp test_balboa_interface.cpp
./test_runner
```

**Test Coverage:**
- ✅ Frame validation and checksum verification
- ✅ Temperature decoding from 7-segment patterns
- ✅ Set mode detection (0x00 blank frames)
- ✅ Binary sensor state tracking (Light, Jets, Heater)
- ✅ Error code recognition (HH, OH, SA, etc.)
- ✅ Boot sequence detection
- ✅ Stability filtering (3-frame threshold)

**Output Example:**
```
============================================================
Running 10 tests...
============================================================

✓ frame_checksum_validation                 (2ms)
✓ temperature_decoding                      (1ms)
✓ set_mode_detection                        (1ms)
✓ binary_sensor_states                      (1ms)
✓ error_code_detection                      (2ms)
✓ heater_state_changes                      (1ms)
✓ boot_sequence_detection                   (1ms)
✓ frame_decoder_helpers                     (1ms)
✓ all_scenarios_valid                       (3ms)
✓ stability_filtering                       (1ms)

============================================================
Passed: 10
Failed: 0
Total:  10
Time:   16ms
============================================================

SUCCESS - All tests passed!
```

---

### Option 2: On-Device Testing via Serial

Upload firmware with test mode enabled (no hardware needed):

```cpp
#include "Balboa_TestMode.h"

BalboaTestMode testMode;

void setup() {
    testMode.begin(115200);
    
    // Optional: inject frame immediately
    testMode.injectFrame(0x2F3704);  // 79°F with Light ON
}

void loop() {
    testMode.loop();
}
```

**Serial Commands:**

```
FRAME:0x2F3704        - Inject single frame (79°F, Light ON)
SCENARIO:1            - Run scenario (1-6)
SEQUENCE:0x2F3704,0x2D3704,0x2F3704  - Run frame sequence
STOP                  - Stop current sequence
STATUS                - Show test status
INFO                  - Show last frame details
HELP                  - Show help
```

**Example Session:**
```
> FRAME:0x2F3704
[#1] Injected frame 0x2f3704

> SCENARIO:2
[TEST] Running scenario 2: Temperature Adjustment (79→75°F)
[TEST] Starting sequence with 12 frames

> STOP
[TEST] Sequence stopped

> STATUS
Status:
  Frames injected: 13
  Last frame: 0x2f3704
  Sequence running: NO
```

---

### Option 3: Web Dashboard

Test via browser interface (no hardware needed):

```cpp
#include "Balboa_WebDashboard.h"

BalboaWebDashboard dashboard;

void setup() {
    Serial.begin(115200);
    
    // Connect to WiFi first
    WiFi.begin("SSID", "PASSWORD");
    while (WiFi.status() != WL_CONNECTED) delay(100);
    
    dashboard.begin();  // Starts web server on port 80
    Serial.println("Dashboard: http://" + WiFi.localIP().toString());
}

void loop() {
    dashboard.loop();
}
```

**Features:**
- 🎨 Real-time status display
- 🧩 Frame injection interface (hex input)
- 🔄 6 predefined test scenarios
- 📊 Live binary sensor monitoring
- 📜 Injection history
- 📱 Mobile responsive

**Access:** Open browser to `http://192.168.x.x` (your ESP8266 IP)

---

## 📊 Test Scenarios

All three testing methods use the same 6 realistic spa operation scenarios:

| # | Scenario | Frames | Duration | Description |
|---|----------|--------|----------|-------------|
| 1 | **Normal Operation** | 3 | 1.5s | Stable 79°F, Light ON, all systems normal |
| 2 | **Temperature Adjustment** | 12 | 6s | User presses COOL: 79°F → 75°F (set mode detected) |
| 3 | **Heater Activation** | 9 | 4.5s | System reaches target, heater cycles on/off |
| 4 | **Error Code** | 5 | 2.5s | HH (High Heat) error triggered and cleared |
| 5 | **Lights & Jets Toggle** | 7 | 3.5s | Light and Jets button presses detected |
| 6 | **Boot Sequence** | 4 | 2s | System startup from blank display to ready |

---

## 🔧 Test Frames Reference

Frame format: `0xPPPPPP` where each pair of hex digits represents bit patterns:

```
Frame: 0x2F3704
  ├─ P1 (0x2F): Temperature info + Heater bit
  ├─ P2 (0x37): Tens digit (7-segment)
  ├─ P3 (0x04): Ones digit (7-segment)
  └─ P4 (0x??): Heater, Jets, Light, Checksum bits

Common test frames:
0x2F3704 → 79°F, Light ON, Heater OFF
0x2D3704 → 75°F, Light ON, Heater OFF
0x2F3F04 → 79°F, Light ON, Heater ON
0x000000 → Blank (Set Mode entry)
0x1F7F5C → Error "HH" (High Heat)
```

---

## 🔌 Hardware Setup

### RJ45 Connector Pinout
<img src="https://github.com/J0E-Cool/Balboa-GS100/blob/main/extras/docs/RJ45-jack.png">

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
| **BALBOA_GS100_VL260-FSD.md** | Complete specification | All features, constraints, APIs |
| **QUICK_REFERENCE.md** | Quick guide | Feature matrix, API reference, use cases |
| **IMPLEMENTATION_GUIDE.md** | API documentation | Class methods, parameters, return types |
| **IMPLEMENTATION_STEPS.md** | Implementation roadmap | Phase 12 tasks, testing checklist |
| **TESTING_FRAMEWORK.md** | Testing guide | Virtual + On-device + Web testing |

---

## 🚀 Getting Started

### Installation
1. Clone repository: `git clone <repo>`
2. Install PlatformIO: `pip install platformio`
3. Build firmware: `platformio run --environment d1_mini`
4. Upload to Wemos D1 mini: `platformio run --target upload --environment d1_mini`
5. On first boot: ESP creates AP "Balboa-Setup" for WiFi configuration
6. Connect to AP and configure WiFi credentials via web portal (192.168.4.1)
7. Access WebDashboard at ESP's IP address (shown on Serial Monitor)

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

### ⏳ Phase 12+ - Future Implementation
1. **Spa Data Integration** - Connect real spa frames to WebDashboard
2. **MQTT Provisioning** - Enable MQTT for Home Assistant (currently disabled)
3. **OTA Updates** - Over-The-Air firmware updates
4. **Enhanced Web UI** - Real-time dashboard with live updates
5. **Mobile App** - Native mobile control application

---

## 📄 License

MIT License - See LICENSE file for details

---

## 🔗 Reference Implementations

Similar open-source Balboa spa control projects for research and integration patterns:

### Balboa GS510SZ (Magnus Per)
- **Repository:** https://github.com/MagnusPer/Balboa-GS510SZ
- **Focus:** GS510SZ controller with topside panel control
- **Relevant:** Button-press timing, frame validation patterns
- **Integration:** MQTT, sensor decoding strategies

### Balboa Worldwide App (Chris Cutrer)
- **Repository:** https://github.com/ccutrer/balboa_worldwide_app
- **Focus:** Cross-platform Balboa controller support (BP Series, GL2000, etc.)
- **Relevant:** Protocol reverse engineering, feature detection
- **Integration:** Web API layer, multi-brand controller abstraction

### kgstorm VL260 Implementation (ESPHome)
- **Repository:** https://github.com/kgstorm/Balboa-GS100-with-VL260-topside
- **Focus:** ESP32 implementation with ESPHome framework
- **Relevant:** ISR optimization, stability filtering (3-frame threshold)
- **Integration:** Home Assistant binary sensors, MQTT auto-discovery

These projects provide valuable reference implementations for signal protocol verification, frame validation strategies, and MQTT publishing patterns used in this system.
