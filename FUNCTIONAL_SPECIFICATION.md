# Functional Specification: Balboa Spa Control System

**Project:** Balboa-GS100 / VL260 WiFi Control Interface  
**Version:** 1.0  
**Date:** 2026-01-31  
**Status:** In Development  
**Platform:** ESP8266 (Wemos D1 mini)

---

## 1. Executive Summary

This document defines the functional requirements for a WiFi-enabled remote control system for Balboa spa controllers (models GS100 and VL260). The system captures real-time display data from the spa controller via interrupt-driven bit-banging protocol and provides remote control capabilities through button simulation.

---

## 2. Functional Requirements

### 2.1 Data Acquisition

#### Requirement FA-001: Display Signal Monitoring
- **Description:** System SHALL continuously monitor the display clock and data signals from the spa controller
- **Method:** Hardware interrupt on rising edge of clock signal (10 kHz)
- **Data Format:** 24-bit frame containing display data and status flags
- **Timing:** One complete frame every ~2.4ms
- **Error Handling:** Detect and recover from signal loss (timeout: 5ms)

#### Requirement FA-002: 7-Segment Display Decoding
- **Description:** System SHALL decode 7-segment encoded display digits into human-readable characters
- **Supported Characters:**
  - Numeric: 0-9
  - Letters: A, C, E, H, J, L, M, N, P, Q, R, U, W, a-z subset
  - Special: Space, hyphen
- **Mapping:** Lookup table conversion (binary pattern → ASCII)
- **Fallback:** Display "?" for unknown patterns

#### Requirement FA-003: Temperature Detection
- **Description:** System SHALL automatically recognize temperature values on the display
- **Format:** Two-digit numeric display (e.g., "38" = 38°C)
- **Range:** 0-99°C
- **Validation:** Temperature valid only when first digit is space

#### Requirement FA-004: Status Bit Extraction
- **Description:** System SHALL extract three control status bits from display frame
- **Bits:**
  - Bit 21: Jets pump running status
  - Bit 22: Light on/off status
  - Bit 23: Heater element running status
- **Type:** Boolean (0=off, 1=on)

---

### 2.2 Spa Mode Detection

#### Requirement FM-001: Mode Recognition
- **Description:** System SHALL automatically detect current spa operating mode from display text
- **Supported Modes:**
  - **ECO:** Low-power mode (display: "Eco")
  - **STANDARD:** Normal operation (display: "St")
  - **SLEEP:** Standby/sleep mode (display: "Sl")
  - **UNKNOWN:** Display text not recognized as mode
- **Detection:** Pattern matching on decoded display text
- **Update Frequency:** Per frame (every ~2.4ms)

---

### 2.3 Temperature Control

#### Requirement FC-001: Remote Temperature Setting
- **Description:** System SHALL support setting spa temperature via remote API/interface (Home Assistant, App, etc.)
- **Input:** Desired temperature in °C (range: 26-40°C typical)
- **Precondition:** System must be able to read current set temperature from display
- **System Actions (Automated):**
  1. **Read Current Temperature:**
     - System calls `getTargetTemperature()` to obtain currently configured temperature from display
     - This initiates a warm button press to capture the displayed value
     - Current set temperature is stored in `state.targetTemperature`
  2. **Calculate Required Presses:**
     - System calculates difference: `pressCount = |currentTemp - targetTemp|`
     - Determines button type: WARM for increase, COOL for decrease
  3. **Execute Button Sequence:**
     - System calls `setTemperature(targetTemp)` with desired value
     - Generates sequence of WARM or COOL button presses
     - Each press: 120ms hold + 500ms inter-press delay
     - Total time for adjustment: `pressCount × 620ms`
  4. **Verify Completion:**
     - Set mode automatically exits after 2 seconds without blinking pattern
     - New temperature displayed on spa controller
     - Application polls `getTemperature()` to confirm final value
- **API Reference:**
  - `float getTargetTemperature()` - Read current set temperature
  - `void setTemperature(int targetTemp)` - Initiate remote temperature adjustment
  - `float getTemperature()` - Verify current temperature after change
- **Safety Constraints:**
  - Valid range: 26-40°C (configurable per spa model)
  - Maximum single adjustment: ±10°C per cycle
  - Operation timeout: ~10 seconds total (5s for button presses + 2s timeout + buffer)
- **Example:**
  ```
  Input: setTemperature(39) when current is 35°C
  → Read current: 35°C
  → Calculate: 4 presses needed
  → Send: 4× Warm button (620ms each = 2.48s total)
  → Verify: getTemperature() confirms 39°C
  ```

#### Requirement FC-002: Current Temperature Reading
- **Description:** System SHALL provide current water temperature from display
- **Update:** Real-time as displayed
- **Accuracy:** Same as spa controller display
- **Availability:** Valid only during numeric display mode

---

### 2.4 Remote Button Control

#### Requirement FB-001: Button Press Simulation
- **Description:** System SHALL simulate physical button presses on the spa controller
- **Buttons:**
  - Warm (Temperature Up)
  - Cool (Temperature Down)
  - Light (Toggle light)
  - Jets (Toggle jets pump)
- **Method:** GPIO pin held LOW for ~120ms, then returned to INPUT
- **Debounce:** Hardware handles (spa controller side)

#### Requirement FB-002: Mode Cycling
- **Description:** System SHALL support changing spa operating mode
- **Method:** Sequential button presses (Cool, then Light)
- **Sequence:** 150ms Cool press → 300ms delay → Light press
- **Cycles:** Automatic mode rotation (ECO → STANDARD → SLEEP → ECO)
- **Verification:** Confirm mode change via status polling

#### Requirement FB-003: Button Timing
- **Description:** System SHALL respect timing constraints for button presses
- **Default Duration:** 120ms per button press
- **Inter-press Delay:** Configurable (500ms for temperature changes)
- **Mode Change Delay:** 1200ms between mode cycle attempts

---

### 2.5 State Management

#### Requirement FS-001: State Persistence
- **Description:** System SHALL maintain current state of all monitored parameters
- **State Elements:**
  - Current water temperature
  - Target water temperature
  - Display text/mode
  - Jets status
  - Light status
  - Heater status
- **Update:** Automatic on each frame decode
- **Access:** Read-only for application code

#### Requirement FS-002: Buffer Management
- **Description:** System SHALL manage display data buffers for frame assembly
- **Buffer Size:** 24 bytes (one bit per element)
- **Fill Method:** Interrupt-driven (one bit per clock cycle)
- **Ready Detection:** Buffer full detection + timeout handling
- **Thread Safety:** Interrupt-atomic operations only

#### Requirement FE-003: Edit/Set Mode Recognition
- **Description:** System SHALL detect when user is actively adjusting spa settings
- **Detection Method:** Display pattern recognition (zero-detection and blinking)
- **Indicators:**
  - **Zero Display:** Both p2 and p3 segments show 0x00 (blank display)
  - **Blinking Pattern:** Alternating display between temperature value and blank (0x00)
- **Meaning:** User has pressed a temperature adjustment button (Warm/Cool)
- **API:** `bool isInSetMode()` - returns true when in adjustment mode
- **Timeout:** Automatically exits set mode after 2 seconds without pattern

#### Requirement FE-004: Blinking Display Pattern
- **Description:** System SHALL recognize blinking pattern when temperature is being adjusted
- **Pattern:** Display alternates between:
  - Frame N: Temperature value (e.g., "38" for 38°C)
  - Frame N+1: Blank display (0x00 in p2/p3)
  - Frame N+2: Temperature value again
- **Frequency:** Alternates every ~2.4ms (one frame per cycle)
- **Trigger:** User presses Warm or Cool button
- **Exit Condition:** No blinking detected for 2000ms (SET_MODE_TIMEOUT_MS)

#### Requirement FE-005: Status Message Decoding
- **Description:** System SHALL recognize error and status messages on spa display
- **Display Format:** Two-character codes (p2 and p3 segments)
- **Codes Supported:**
  - `--`, `HH`, `OH`, `SA`, `Sb`, `Sn`, `HL`, `LF`, `dr`, `dy`, `IC`
  - See detailed codes in section 2.7
- **API:** `String getStatusMessage()` and `String getStatusMeaning()`
- **Stability:** 3 consecutive identical frames before publishing

#### Requirement FE-006: Target Temperature Reading
- **Description:** System SHALL support reading currently set target temperature via button press
- **Method:** `float getTargetTemperature()`
- **Operation:** Single call initiates warm button press, captures displayed value
- **Timing:** Completes within 500ms
- **Storage:** Stored in `state.targetTemperature`

#### Requirement FE-007: Mode Change Control
- **Description:** System SHALL support cycling through operating modes
- **Method:** `void changeMode()`
- **Sequence:** Warm press followed by Light press (within 1 second)
- **Modes Cycle:** ECO → SLEEP → STANDARD → ECO (loop)

#### Requirement FE-008: User-Initiated Temperature Change Monitoring
- **Description:** System SHALL monitor and track when spa user adjusts temperature at the spa display
- **Detection Trigger:**
  1. User presses WARM or COOL button on physical spa controller remote
  2. System detects set mode entry via `isInSetMode()` - blinking pattern detected
  3. Display alternates between temperature value and blank (0x00)
- **System Actions (Passive Monitoring):**
  1. **Detect Set Mode Entry:**
     - Monitor for blinking pattern (alternating 0x00 and temperature)
     - Set `isInSetMode()` flag to true
     - Record entry timestamp
  2. **Track Temperature Changes:**
     - During set mode, continuously update `state.targetTemperature` from display
     - Each detected change is stored immediately
     - Apply stability filtering (3-frame threshold) before publishing
  3. **Exit Set Mode:**
     - Automatically when 2 seconds elapsed without blinking pattern
     - Set `isInSetMode()` flag to false
     - Finalize temperature value
  4. **Publish Changes:**
     - Push temperature update to configured outputs (MQTT, Web API, Home Assistant)
     - Include timestamp of change detection
     - Update state accessible via `getTemperature()` and `getTargetTemperature()`
- **API Reference:**
  - `bool isInSetMode()` - Check if user is currently adjusting temperature
  - `float getTargetTemperature()` - Get currently selected set temperature
  - `float getTemperature()` - Get latest confirmed temperature from display
- **Data Availability:**
  - Real-time: Updated every ~2.4ms (per frame cycle)
  - Stable value: After 3 consecutive identical frames (~7.2ms)
  - Published: Immediately available via API/MQTT when change detected
- **Example:**
  ```
  Timeline of user adjusting temperature from 35°C to 38°C at spa display:
  T0.0s: User presses Warm button on spa remote
  T0.0s: isInSetMode() → true, blinking detected
  T0.1s: Display shows 36°C (1st press)
         getTargetTemperature() → 36°C, published to MQTT
  T0.7s: Display shows 37°C (2nd press)
         getTargetTemperature() → 37°C, published to MQTT
  T1.3s: Display shows 38°C (3rd press)
         getTargetTemperature() → 38°C, published to MQTT
  T3.3s: User stops pressing, set mode timeout
  T3.3s: isInSetMode() → false, final temperature locked at 38°C
  ```

---

## 2.6 Signal Quality & Noise Resilience

#### Requirement FQ-001: Frame Validation
- **Description:** System SHALL validate frame integrity before processing
- **Method:** Checksum validation on p1 and p4
- **Checksum Bits:** p1 bits [6,3,1,0] must be 0, p4 LSB must be 0
- **Invalid Frame:** Discarded without state update
- **Rate:** ~1-5% of frames typical, higher indicates poor signal

#### Requirement FQ-002: Stability Filtering
- **Description:** System SHALL filter transient single-frame glitches
- **Temperature:** Requires 3 consecutive identical values
- **Binary States:** Heater/Pump/Light require 3 stable frames
- **Benefit:** Eliminates noise-induced false readings
- **Latency:** ~7.2ms delay (3 frames @ 2.4ms each)

#### Requirement FQ-003: Heater Hysteresis
- **Description:** System SHALL debounce heater control to prevent fluttering
- **Behavior:**
  - **ON:** Immediate when heater bit set (responsive)
  - **OFF:** Requires 1000ms continuous off before reporting off (stable)
- **Purpose:** Prevent transient signal drops from toggling heater repeatedly

---

## 3. Technical Requirements

### 3.1 Hardware Requirements

#### HW-001: Microcontroller
- **Platform:** ESP8266 (Wemos D1 mini)
- **Frequency:** 80/160 MHz configurable
- **Flash:** Minimum 2MB
- **RAM:** Minimum 160KB available

#### HW-002: Signal Interfacing
- **Clock Signal:** Input, 10 kHz square wave (3.3V logic)
- **Data Signal:** Input, serial data (3.3V logic)
- **Button Outputs:** 4× GPIO outputs, open-drain capable
- **Signal Levels:** Full 3.3V CMOS logic levels

### 3.2 Performance Requirements

#### PF-001: Response Time
- **Button Press:** <10ms from request to GPIO low
- **Display Update:** <5ms from data capture to state update
- **Mode Change:** <1.5s (including verification)

#### PF-002: CPU Usage
- **ISR Duration:** <5µs (10 kHz clock tolerance)
- **Main Loop:** Non-blocking design, minimal blocking sections
- **Idle Time:** Available for WiFi, MQTT, web server

#### PF-003: Memory Usage
- **Static Buffers:** <512 bytes total
- **Heap Usage:** Dynamic only for WiFi/MQTT (not in ISR)
- **Stack Margin:** Minimum 1KB free during ISR execution

### 3.3 Communication Requirements

#### CM-001: WiFi Integration
- **Standard:** IEEE 802.11 b/g/n
- **Frequency:** 2.4 GHz
- **Security:** WPA2 (PSK minimum)
- **Connection:** Auto-reconnect on loss

#### CM-002: Web Interface
- **Port:** 80 (HTTP)
- **Update Frequency:** ≥1 Hz (configurable)
- **Format:** HTML with embedded JSON state

#### CM-003: MQTT Support (Optional)
- **Protocol:** MQTT 3.1.1
- **Topics:** Structured hierarchy (spa/status/*, spa/control/*)
- **QoS:** QoS-1 minimum
- **Retain:** Status messages retained for persistence

---

## 4. Interface Specifications

### 4.1 BalboaVL260_Interface Class

#### Public Methods

```cpp
BalboaVL260_Interface(
    uint8_t clk, uint8_t data,
    uint8_t btnWarm, uint8_t btnCool,
    uint8_t btnLight, uint8_t btnJets,
    bool debug = false
)
```
- **Purpose:** Constructor, configure pins
- **Parameters:** GPIO pin assignments, debug flag
- **Exception:** None

```cpp
void begin()
```
- **Purpose:** Initialize hardware, attach ISR
- **Side Effect:** Configures GPIO pins, enables interrupt
- **Must Call:** Before any other method

```cpp
void loop()
```
- **Purpose:** Process completed frames
- **Frequency:** Call from main loop (≥100 Hz)
- **Thread Safe:** No (not reentrant)

```cpp
float getTemperature()
VL260_DisplayState getState()
```
- **Purpose:** Read current state
- **Thread Safe:** Yes (atomic reads)
- **Return:** Current values

---

### 4.2 External Interfaces

#### Configuration File (config.h)
- **Pin Definitions:** Hardware pin mapping
- **WiFi Credentials:** SSID, password
- **MQTT Parameters:** Broker address, port
- **Feature Flags:** Enable/disable MQTT

#### Web API Endpoints
- **GET /:** Status HTML page
- **GET /api/status:** JSON state object
- **POST /api/button/warm:** Simulate warm press
- **POST /api/button/cool:** Simulate cool press
- **POST /api/mode:** Change to specified mode

---

## 5. Testing Requirements

### 5.1 Unit Testing

#### UT-001: 7-Segment Decoder
- Test all supported character encodings
- Verify unknown pattern handling
- Test character lookup performance

#### UT-002: Temperature Detection
- Valid temperature display formats
- Invalid/non-numeric displays
- Edge cases (0°C, 99°C)

#### UT-003: Mode Detection
- All three modes recognized
- Unknown mode handling
- Mode transitions

### 5.2 Integration Testing

#### IT-001: Clock ISR Processing
- 24-bit frame assembly correctness
- Cycle boundary detection
- Interrupt timing validation

#### IT-002: Button Control
- GPIO state changes verified
- Timing accuracy checked
- Multiple button sequences

#### IT-003: WiFi Integration
- Connection establishment
- MQTT publishing (if enabled)
- Web server response

### 5.3 System Testing

#### ST-001: End-to-End Control
- Remote button press → spa response
- Temperature setting → button sequence
- Mode cycling → status verification

#### ST-002: Reliability
- 24-hour continuous operation
- Signal loss recovery
- WiFi reconnection after loss

---

## 6. Data Formats

### 6.1 Display Frame Format

```
Bit Position    Meaning              Data Type
─────────────────────────────────────────────
0-6            Digit 1 (7-seg)      uint8_t (0-127)
7-13           Digit 2 (7-seg)      uint8_t (0-127)
14-20          Digit 3 (7-seg)      uint8_t (0-127)
21             Jets On              bool
22             Light On             bool
23             Heater On            bool
```

### 6.2 State Object (JSON Format)

```json
{
  "temperature": 38.0,
  "targetTemp": 38.0,
  "display": "38",
  "mode": "STANDARD",
  "jets": false,
  "light": true,
  "heater": true,
  "isText": false
}
```

---

## 7. Error Handling

### 7.1 Signal Loss
- **Detection:** No clock pulse for 5ms
- **Action:** Reset frame counter, wait for sync
- **Recovery:** Automatic, transparent to application

### 7.2 Invalid Data
- **7-seg decode:** Unknown patterns → "?"
- **Mode detection:** Unrecognized text → MODE_UNKNOWN
- **Display:** Display "-----" on parse error

### 7.3 WiFi Loss
- **Detection:** Connection timeout
- **Action:** Attempt reconnection with exponential backoff
- **Status:** Unavailable flag in web interface

---

## 8. Future Enhancements

### Phase 2
- [ ] MQTT full integration
- [ ] Home Assistant autodiscovery
- [ ] Temperature scheduling/automation
- [ ] Usage statistics logging

### Phase 3
- [ ] Mobile app integration
- [ ] Voice control (Alexa/Google Home)
- [ ] Energy consumption monitoring
- [ ] Multi-spa support

### Phase 4
- [ ] Machine learning mode optimization
- [ ] Predictive heating
- [ ] Cloud synchronization
- [ ] Multi-user access control

---

## 9. Security Considerations

### 9.1 Credential Management
- [ ] Move WiFi password to secure storage
- [ ] Implement OTA firmware update authentication
- [ ] Add MQTT username/password
- [ ] Use HTTPS for future API endpoints

### 9.2 Access Control
- [ ] Consider authentication for web interface
- [ ] Rate limiting on control endpoints
- [ ] Audit logging for state changes

---

## 10. Appendix: Pin Reference

| Function | Pin | GPIO | Level | Direction |
|----------|-----|------|-------|-----------|
| Clock Input | D5 | 14 | 3.3V | Input |
| Data Input | D6 | 12 | 3.3V | Input |
| Warm Button | D1 | 5 | 3.3V | Output (active low) |
| Cool Button | D2 | 4 | 3.3V | Output (active low) |
| Jets Button | D3 | 0 | 3.3V | Output (active low) |
| Light Button | D4 | 2 | 3.3V | Output (active low) |

---

## Document Information

- **Author:** Development Team
- **Last Modified:** 2026-01-31
- **Review Status:** Draft
- **Next Review:** 2026-02-28

