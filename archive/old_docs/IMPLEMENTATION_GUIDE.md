# Balboa-GS100 Implementation Guide

## Overview

This document provides a comprehensive overview of all implemented functions and interfaces for the Balboa spa control system. The project targets the ESP8266 (Wemos D1 mini) microcontroller and communicates with Balboa spa display controllers.

**Last Updated:** 2026-02-01  
**Project Status:** Phase 11 Complete - All features documented, dual-paradigm framework established  
**Next Step:** Code implementation for Light, Jets, Boot sequence detection  
**Target Platform:** ESP8266 (Arduino Framework)

---

## Table of Contents

1. [Hardware Configuration](#hardware-configuration)
2. [Interface Classes](#interface-classes)
3. [Public API Reference](#public-api-reference)
4. [Constants and Configuration](#constants-and-configuration)
5. [Data Structures](#data-structures)

---

## Hardware Configuration

### Pin Assignments (config.h)

```
ESP8266 Pin Map:
├── Clock Signal (GS100/VL260)  : D5 (GPIO14)
├── Display Data (GS100/VL260)  : D6 (GPIO12)
├── Button Warm                 : D1 (GPIO5)
├── Button Cool                 : D2 (GPIO4)
├── Button Jets                 : D3 (GPIO0)
└── Button Light                : D4 (GPIO2)
```

### Key Configuration Values

| Setting | Value | Purpose |
|---------|-------|---------|
| DISPLAY_BITS | 24 | Number of data bits per cycle |
| FRAME_GAP_US | 3000 | Microseconds to detect new cycle |
| PIN_CLOCK | D5 | Clock signal input (interrupt) |
| PIN_DISPLAY | D6 | Serial data input |

---

## Interface Classes

### 1. BalboaVL100_Interface (Legacy GS100)

**Header:** `src/Balboa_GS100_Interface.h`  
**Implementation:** `src/Balboa_GS100_Interface.cpp`

#### Purpose
Handles communication with Balboa GS100 spa controller using interrupt-driven bit-banging protocol.

#### Constructor
```cpp
BalboaVL100_Interface(
    byte setClockPin,
    byte setReadPin,
    byte setButtonWarmPin,
    byte setButtonLightPin,
    byte setButtonJetsPin,
    byte setButtonCoolPin,
    bool setDebug
);
```

#### Key Features
- **Interrupt-driven**: Uses RISING edge trigger on clock pin
- **Ring buffer**: Decodes 22-bit display data and 2-bit button data
- **7-segment decoder**: Converts 7-segment codes to ASCII characters
- **Temperature tracking**: Monitors current and target water temperatures
- **Debug mode**: Optional serial output for troubleshooting

---

### 2. BalboaVL260_Interface (New VL260 Model)

**Header:** `src/Balboa_VL260_Interface.h`  
**Implementation:** `src/Balboa_VL260_Interface.cpp`

#### Purpose
Modern implementation for newer VL260 spa models with cleaner architecture and enhanced state management.

#### Constructor
```cpp
BalboaVL260_Interface(
    uint8_t clk,
    uint8_t data,
    uint8_t btnWarm,
    uint8_t btnCool,
    uint8_t btnLight,
    uint8_t btnJets,
    bool debug = false
);
```

#### Key Features
- **Cleaner ISR design**: Static instance-based interrupt handling
- **Struct-based state**: `VL260_DisplayState` for organized status
- **Mode detection**: Automatic detection of ECO, STANDARD, SLEEP modes
- **Button control**: Dedicated press methods with timing control
- **Better encapsulation**: Private helper methods for internal logic

---

## Public API Reference

### BalboaVL100_Interface Methods

#### Initialization & Control

| Method | Return | Purpose |
|--------|--------|---------|
| `begin()` | void | Initialize pins and attach clock interrupt |
| `loop()` | bool | Main processing loop, returns true if data ready |
| `stop()` | void | Disable clock interrupt |
| `resetStatus()` | void | Reset all status flags |

#### Temperature Control

| Method | Return | Purpose |
|--------|--------|---------|
| `getTemperature()` | float | Get current water temperature (°C) |
| `getTargetTemperature()` | float | Get target water temperature (°C) |
| `setTemperature(float temp)` | void | Set target temperature (calculates button presses) |

#### Button Control

| Method | Return | Purpose | Status |
|--------|--------|---------|--------|
| `pressWarm()` | void | Simulate warm button (temperature up) | ✅ Implemented |
| `pressCool()` | void | Simulate cool button (temperature down) | ✅ Implemented |
| `pressLight()` | void | Simulate light button (toggle) | ✅ Implemented |
| `pressJets()` | void | Simulate jets button (cycle pump) | ✅ Implemented |
| `changeMode()` | void | Change spa mode (Warm+Light sequence) | ✅ Implemented |

#### Temperature Control

| Method | Return | Purpose | Status |
|--------|--------|---------|--------|
| `getTemperature()` | float | Get current water temperature (°C) | ✅ Implemented |
| `getTargetTemperature()` | float | Get target water temperature (°C) | ✅ Implemented |
| `setTemperature(int targetTemp)` | void | Set target temperature (Remote Control) | ✅ Implemented |

#### Light Control

| Method | Return | Purpose | Status |
|--------|--------|---------|--------|
| `lightOn()` | bool | Query if light is on | ⏳ Needs Implementation |

#### Jets Pump Control

| Method | Return | Purpose | Status |
|--------|--------|---------|--------|
| `jetsOn()` | bool | Query if pump is running | ⏳ Needs Implementation |

#### Mode Control

| Method | Return | Purpose | Status |
|--------|--------|---------|--------|
| `getSpaMode()` | SpaMode | Get current spa mode (ECO, STANDARD, SLEEP) | ✅ Implemented |

#### Heater Status

| Method | Return | Purpose | Status |
|--------|--------|---------|--------|
| `heaterOn()` | bool | Query if heater is active | ⏳ Needs Implementation |

#### System Information

| Method | Return | Purpose | Status |
|--------|--------|---------|--------|
| `isSystemReady()` | bool | Check if boot sequence complete | ⏳ Needs Implementation |
| `getSystemInfo()` | String | Get SSID and software version | ⏳ Needs Implementation |
| `getHeaterConfig()` | String | Get heater configuration ("240V" or "120V") | ⏳ Needs Implementation |

#### Status Monitoring

| Method | Return | Purpose | Status |
|--------|--------|---------|--------|
| `getStateOfClockPin()` | String | Get current clock pin state | ✅ Implemented |
| `getStateOfDisplayPin()` | String | Get current display pin state | ✅ Implemented |
| `getStateOfWarmButtonPin()` | String | Get current warm button pin state | ✅ Implemented |
| `getStatusMessage()` | String | Get error/status code ("HH", "OH", "--", etc.) | ✅ Implemented |
| `getStatusMeaning()` | String | Get human-readable error description | ✅ Implemented |

#### Public Properties

| Property | Type | Purpose |
|----------|------|---------|
| `waterTemperature` | float | Current water temperature |
| `targetTemperature` | float | Target water temperature |
| `LCD_display` | String | Current display text |
| `displayHeater` | bool | Heater running status |
| `displayJets` | bool | Jets running status |
| `displayLight` | bool | Light on/off status |

---

### BalboaVL260_Interface Methods

#### Initialization & Control

| Method | Return | Purpose |
|--------|--------|---------|
| `begin()` | void | Initialize pins and attach clock interrupt |
| `loop()` | void | Main processing loop (processes frames) |

#### Status Queries

| Method | Return | Purpose |
|--------|--------|---------|
| `getTemperature()` | float | Get current water temperature (°C) |
| `getDisplayText()` | String | Get raw display text |
| `getSpaMode()` | SpaMode | Get current spa mode (enum) |
| `jetsOn()` | bool | Check if jets are running |
| `lightOn()` | bool | Check if light is on |
| `heaterOn()` | bool | Check if heater is running |

#### Button Control

| Method | Return | Purpose |
|--------|--------|---------|
| `pressWarm()` | void | Press warm/up button (~120ms) |
| `pressCool()` | void | Press cool/down button (~120ms) |
| `pressLight()` | void | Press light button (~120ms) |
| `pressJets()` | void | Press jets button (~120ms) |
| `nextSpaMode()` | void | Cycle to next spa mode |
| `setSpaMode(SpaMode)` | bool | Set specific spa mode (returns success) |

---

## Constants and Configuration

### Temperature Control (BalboaVL100_Interface)

```cpp
const unsigned long buttonPressTimerMillis = 500;
// Milliseconds between consecutive temperature button presses

const unsigned int delayToLeaveChangeMode = 3000;
// Milliseconds required to exit change mode
```

### Display Timing (Both Interfaces)

```cpp
const byte displayDataBits = 22;        // Display data bits per cycle
const byte totalDataBits = 24;          // Total pulses per cycle
const unsigned int durationNewCycle = 5000;  // Cycle detection (microseconds)
```

### Signal Parameters

```cpp
#define DISPLAY_BITS 24         // Number of bits transmitted per cycle
#define FRAME_GAP_US 3000       // Gap to detect frame boundary (microseconds)
```

---

## Data Structures

### SpaMode Enumeration

```cpp
enum SpaMode {
    MODE_UNKNOWN,    // Display not yet recognized
    MODE_ECO,        // Economy mode (low power)
    MODE_STANDARD,   // Standard operation mode
    MODE_SLEEP       // Sleep/standby mode
};
```

### VL260_DisplayState Struct (BalboaVL260_Interface)

```cpp
struct VL260_DisplayState {
    float lastTemperature;      // Current water temperature
    bool temperatureValid;      // Temperature reading is valid
    String displayText;         // Raw display text
    bool jets;                  // Jets running flag
    bool light;                 // Light on flag
    bool heater;                // Heater running flag
    SpaMode spaMode;           // Current spa mode
};
```

---

## Signal Protocol

### Communication Format

The spa controller transmits a **24-bit frame** at approximately **10 kHz** clock frequency:

```
Frame Structure (24 bits):
├── Bits 0-6   : 7-segment display digit 1
├── Bits 7-13  : 7-segment display digit 2
├── Bits 14-20 : 7-segment display digit 3
├── Bit 21     : Jets status
├── Bit 22     : Light status
└── Bit 23     : Heater status
```

### 7-Segment Decoding

Display digits are encoded as 7-segment patterns:
- **Numeric mode** (0-9): Displayed when digit 1 is empty
- **Text mode**: Special character mappings (E, C, L, r, o, y, etc.)

---

## Integration Example

### Using BalboaVL260_Interface

```cpp
#include "Balboa_VL260_Interface.h"
#include "config.h"

BalboaVL260_Interface spa(PIN_CLOCK, PIN_DISPLAY, 
                          PIN_BTN_WARM, PIN_BTN_COOL,
                          PIN_BTN_LIGHT, PIN_BTN_JETS);

void setup() {
    spa.begin();  // Initialize pins and interrupts
}

void loop() {
    spa.loop();   // Process incoming frames
    
    // Check status
    float temp = spa.getTemperature();
    if (spa.jetsOn()) {
        // Jets are running
    }
    
    // Control buttons
    if (buttonPressed) {
        spa.pressWarm();  // Increase temperature
    }
}
```

---

## Implementation Notes

### Performance Considerations

- **ISR Execution**: Clock ISR runs at ~10 kHz (100µs per call)
- **Frame Processing**: ~240µs per frame (24 bits × 10 µs)
- **Loop Integration**: Non-blocking main loop design
- **Memory Usage**: Minimal (static buffers, no dynamic allocation in ISR)

### Known Limitations

- **GS100 Interface**: Some button control methods are stubs (`switchLight()`, `switchJets()`)
- **Mode Detection**: VL260 mode auto-detection may not cover all display modes
- **WiFi Credentials**: Currently hardcoded in main.cpp (security consideration)

### Debugging

Enable debug output by passing `true` to constructor:

```cpp
BalboaVL260_Interface spa(PIN_CLOCK, PIN_DISPLAY, ..., true);
// Or configure via debug flag parameter
```

Debug output includes:
- Frame decode results
- Temperature readings
- Button state changes
- Mode transitions

---

## Related Files

- **Configuration**: [src/config.h](src/config.h)
- **Main Application**: [src/main.cpp](src/main.cpp), [src/main.ino](src/main.ino)
- **Header Files**: [src/Balboa_GS100_Interface.h](src/Balboa_GS100_Interface.h), [src/Balboa_VL260_Interface.h](src/Balboa_VL260_Interface.h)
- **Implementation**: [src/Balboa_GS100_Interface.cpp](src/Balboa_GS100_Interface.cpp), [src/Balboa_VL260_Interface.cpp](src/Balboa_VL260_Interface.cpp)

---

## Version History

| Version | Date | Changes |
|---------|------|---------|
| 1.0 | 2026-01-31 | Initial documentation for dual interface (GS100 & VL260) |

