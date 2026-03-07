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

### 2.0 Operating Principles - Dual Control Paradigm

#### Overview
This system supports **two independent operating paradigms** that apply to all controllable spa functions (temperature, light, jets, mode, heater). These paradigms can be used simultaneously and independently.

#### Principle 1: Passive Monitoring Mode (User Initiates at Spa Panel)
**Scenario:** Spa user adjusts settings directly on the physical spa controller panel.

**System Behavior:**
1. User presses button(s) on spa controller (e.g., Warm, Light, Jets)
2. System detects changes via display signal analysis
3. System tracks state transitions in real-time
4. System publishes updates to remote interfaces:
   - MQTT (Home Assistant, automation platforms)
   - HTTP REST API (web dashboard)
   - JSON state snapshots (every frame update)
5. Remote users/systems receive live updates of spa status

**Characteristics:**
- ✅ Zero latency on state detection (every 2.4ms per frame)
- ✅ Real-time synchronization across all connected devices
- ✅ No network dependency for physical spa operation
- ⚠️ User must interact with physical panel (requires spa location access)
- **Applies To:** All features - Temperature, Light, Jets, Mode, Heater, etc.

**Example Timeline:**
```
T0: User presses Warm button at spa panel
T0: System detects change via display blinking pattern
T0-100ms: getTargetTemperature() returns updated value
T0-100ms: MQTT message published: {"target_temp": 36}
T0-100ms: REST API endpoint /api/spa returns updated JSON
T0-100ms: Remote user sees temperature increased in Home Assistant
```

---

#### Principle 2: Remote Control Mode (Remote System Initiates)
**Scenario:** Remote user/automation sends command via Home Assistant, HTTP API, or other interface.

**System Behavior:**
1. Remote command received (e.g., `setTemperature(39)`, `pressLight()`, `pressJets()`)
2. System validates command (range check, state validation, timing constraints)
3. System auto-reads current state if needed (e.g., current temperature before calculating presses)
4. System executes command by simulating button presses on physical panel
5. System monitors display for confirmation of change
6. System returns success/failure and new state to remote caller

**Characteristics:**
- ✅ Full remote control without physical panel access
- ✅ Automation integration (Home Assistant scenes, automations)
- ✅ Time-scheduled operations (turn off light at 11 PM)
- ✅ Multi-action sequences (set temp to 38°C, enable jets, turn on light)
- ⚠️ Network dependency (WiFi must be available)
- ⚠️ Execution time depends on button press sequence (~500ms-3s typical)
- **Applies To:** All features - Temperature, Light, Jets, Mode, etc.

**Example Timeline:**
```
T0: Remote command: POST /api/spa/light/toggle
T0-50ms: System processes request, current state: off
T0-100ms: System executes: pressLight()
T0-120ms: GPIO held low for button press (120ms)
T0-240ms: Button press released, system monitoring display
T0-300ms: Display updated, lightOn() now returns true
T0-350ms: HTTP response returned: {"light": true, "status": "success"}
T0-350ms: MQTT published: {"light": true}
T0-350ms: Home Assistant updated via MQTT
```

---

#### Feature Matrix: Which Paradigm Applies?

| Feature | Passive Monitoring | Remote Control | Notes |
|---------|-------------------|-----------------|-------|
| Temperature | ✅ FE-008 | ✅ FC-001 | Both fully supported |
| Light | ✅ FE-009 | ✅ FB-006 | New, independent |
| Jets Pump | ✅ FE-010 | ✅ FB-007 | New, independent |
| Mode Cycling | ✅ FE-011 | ✅ FB-004 | Both fully supported |
| Heater | ✅ FE-012 | TBD | Status only currently |
| Error Codes | ✅ FE-005 | N/A | Read-only, no control |
| Current Temp | ✅ FC-002 | N/A | Read-only, no control |

---

#### Synchronization & Consistency
- **State Coherence:** System maintains single source of truth for all spa parameters
- **Conflict Resolution:** If user at panel and remote both press buttons: Last-write-wins (display shows final state, system publishes latest)
- **Update Frequency:** All changes detected and published within 1 frame cycle (~2.4ms) for passive mode, or within timeout for remote mode
- **Offline Handling:** If WiFi unavailable, remote commands queued (up to 10 pending); physical panel continues normal operation

---

### 2.2 Data Acquisition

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
- **Display Format:** Integer values only, no decimal places
- **Range:** 0-99°C
- **Invalid/No Data:** Display as "--°C" (two dashes) in web interface
- **Validation:** Temperature valid only when first digit is space

#### Requirement FA-004: Status Bit Extraction
- **Description:** System SHALL extract three control status bits from display frame
- **Bits:**
  - Bit 21: Jets pump running status
  - Bit 22: Light on/off status
  - Bit 4 (s1 Bit 2, 0x04): Heater element running status *(nicht Bit 23 – durch Hardware-Messung verifiziert)*
- **Type:** Boolean (0=off, 1=on)

#### Requirement FA-005: System Boot & Initialization Sequence Recognition
- **Description:** System SHALL recognize and interpret the standard display boot sequence after power-up
- **Boot Sequence Display Order:**
  1. **SSID (System Software ID)** - Three-digit code displayed in sequence
     - **Format:** `XXX YY ZZ` (three separate displays)
     - **Meaning:**
       - First digit group: Equipment category (e.g., 1 for VS, 0 for GS)
       - Second digit group: Controller model number
       - **Third digit group: Software version** ⚠️ **Important:** This version must match system configuration
     - **Example:** If displaying `100 67 38`, then VS511SZ model with Software version 38
     - **Duration:** Each number displayed approximately 1-2 seconds
  
  2. **Heater Configuration Indicator** - Single two-character code
     - **"24"** = System configured for 240VAC heater (3-6 kW range)
       - Expected for all VS models operating at 240VAC
       - Indicates higher power heater configuration
     - **"12"** = System configured for 120VAC or effective lower power
       - Expected for all VS models operating at 120VAC
       - Expected for all GS models (standard 120VAC configuration)
       - Note: 4 kW heater at 240VAC operates equivalently to 1 kW at 120VAC
     - **Duration:** Displayed approximately 1-2 seconds
  
  3. **Priming Mode Indicator** - Two-character code
     - **"Pr"** = Priming mode active (pump prime sequence starting)
     - Indicates system is in initial fill/prime cycle before normal operation
     - Only appears if circulation pump priming needed
     - **Duration:** Variable, depends on system configuration
  
  4. **Return to Normal Operation**
     - After boot sequence completes: Display shows current temperature or status
     - System ready for normal operation (display updates every ~2.4ms)
     - User can interact with buttons normally
  
- **Typical Boot Sequence Timeline:**
  ```
  T0.0s: Power applied to spa controller
  T0.5s: Display activates (LEDs light up)
  T1.0s: SSID first number displayed (e.g., "1")
  T2.5s: SSID second number displayed (e.g., "00")
  T4.0s: SSID third number displayed - SOFTWARE VERSION (e.g., "38")
  T5.5s: Heater config displayed (e.g., "24" or "12")
  T7.0s: Priming mode indicator (if applicable) (e.g., "Pr")
  T9.0s: Display shows current temperature or "-- " (unknown)
  T9.5s: System fully operational, ready for commands
  ```
  
- **System Actions During Boot:**
  1. **Version Validation:** Compare displayed software version against expected configuration
     - If mismatch detected: Log warning, may indicate wrong controller installed
  2. **Power Configuration Detection:** Record heater configuration (240V or 120V)
     - Affects interpretation of heater capability
     - Informs remote users of system configuration
  3. **Priming Detection:** If "Pr" appears, system is in circulation prime cycle
     - Heater may not operate during this phase
     - Pump running for initial water circulation
  4. **Ready State Detection:** Once normal display appears, system is fully operational
  
- **API & Monitoring:**
  - Boot sequence automatically tracked by system
  - Version info accessible: `getSystemInfo()` or via API endpoint `/api/spa/info`
  - Heater config accessible: `getHeaterConfig()` returns "240V" or "120V"
  - Boot complete flag: `isSystemReady()` returns true when fully operational
  - Boot sequence events published to MQTT for diagnostics
  
- **Diagnostic Use Cases:**
  - Verify correct controller installed (check SSID version)
  - Confirm heater power configuration
  - Detect if system stuck in priming mode (>30 seconds)
  - Monitor boot completion time for troubleshooting
  
- **Limitations:**
  - Cannot currently disable or skip boot sequence
  - Boot sequence timing varies by controller model
  - Soft-reset behavior not fully tested

---

### 2.3 Spa Mode Detection

#### Requirement FM-001: Mode Recognition
- **Description:** System SHALL automatically detect current spa operating mode from display text
- **Supported Modes:**
  - **ECO:** Low-power mode (display: "Ec")
  - **STANDARD:** Normal operation (display: "St")
  - **SLEEP:** Standby/sleep mode (display: "Sl")
  - **UNKNOWN:** Display text not recognized as mode
- **Detection:** Pattern matching on decoded display text
- **Update Frequency:** Per frame (every ~2.4ms)

---

### 2.4 Temperature Control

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

### 2.5 Remote Button Control

#### Requirement FB-001: Button Press Simulation
- **Description:** System SHALL simulate physical button presses on the spa controller
- **Buttons:**
  - Warm (Temperature Up)
  - Cool (Temperature Down)
  - Light (Toggle light)
  - Jets (Toggle jets pump)
- **Method:** GPIO pin held HIGH for ~120ms (idle = OUTPUT LOW, press = OUTPUT HIGH via optocoupler → spa PCB sees 5V); pin stays OUTPUT throughout
- **Debounce:** Hardware handles (spa controller side)

#### Requirement FB-008: Continuous Temperature Hold (Long-Press)
- **Description:** System SHALL support continuous GPIO hold for WARM/COOL buttons to enable sustained temperature adjustment without repeated API calls
- **Trigger:** Web UI `mousedown` / `touchstart` on WARM or COOL button
- **Release:** Web UI `mouseup`, `mouselete`, `touchend`, or `touchcancel` on same button
- **GPIO Behavior:**
  - `holdWarm(true)` / `holdCool(true)`: GPIO set to OUTPUT HIGH immediately (waits for active frame to finish, max 500ms)
  - `holdWarm(false)` / `holdCool(false)`: GPIO set to OUTPUT LOW
  - Pin remains OUTPUT throughout; no mode change on hold or release
- **Safety Auto-Release:** If `holdWarm(false)` / `holdCool(false)` is never called (e.g. network loss), system automatically releases after **10 seconds** in `loop()`
- **Manual Target Temperature:** When spa not connected (`isTemperatureFromSpa() == false`), `increaseTargetTemp()` / `decreaseTargetTemp()` is called once at hold-start
- **API:**
  - `void holdWarm(bool hold)` - Hold WARM button (true=press, false=release)
  - `void holdCool(bool hold)` - Hold COOL button (true=press, false=release)
- **Web Endpoints:**
  - `POST /api/button/warm/hold` → `holdWarm(true)`
  - `POST /api/button/warm/release` → `holdWarm(false)`
  - `POST /api/button/cool/hold` → `holdCool(true)`
  - `POST /api/button/cool/release` → `holdCool(false)`
- **Example:**
  ```
  User holds WARM button in browser:
  → mousedown → POST /api/button/warm/hold → GPIO13 HIGH
  → (user holds 3 seconds)
  → mouseup   → POST /api/button/warm/release → GPIO13 LOW

  Network loss during hold:
  → holdWarm(true) called, timer starts
  → after 10s: loop() auto-releases → GPIO13 LOW
  ```
- **Description:** System SHALL provide remote control for spa illumination (Scenario 2: Remote Control Paradigm)
- **Control:** Toggle on/off via "Light" button press
- **Behavior:**
  - **Initial State:** Light status read from Bit 22 (display frame)
  - **Toggle Operation:** Each button press toggles light state (on ↔ off)
  - **Auto-Timeout:** Light automatically turns off after 4 hours if left on
  - **Safety:** If timeout occurs, next button press re-enables
- **API:**
  - `bool lightOn()` - Query current light status
  - `void pressLight()` - Simulate button press (toggle light)
- **Status Polling:**
  - Light state updated every frame cycle (~2.4ms)
  - Stable value confirmed after 3 consecutive identical frames
- **Example:**
  ```
  Initial: lightOn() → false (off)
  Action:  pressLight()
  Result:  lightOn() → true (on)
  Action:  pressLight()
  Result:  lightOn() → false (off)
  Action:  (wait 4 hours)
  Result:  lightOn() → false (auto-timeout, system detects)
  ```

#### Requirement FB-007: Remote Jets Pump Control
- **Description:** System SHALL provide remote control for spa circulation pump with speed regulation (Scenario 2: Remote Control Paradigm)
- **Control:** Press "Jets" button to cycle through pump states
- **Pump States:**
  - **Off:** Pump not running, all circulation stopped
  - **Low Speed:** Pump running at low speed for heating and filtration (automatic during certain cycles)
  - **High Speed:** Pump running at high speed for water circulation and massage
- **Behavior:**
  - **State Cycling:** Each press cycles through available speeds (Off → Low → High → Off)
  - **Low Speed Auto:** May run automatically during heating/filtration cycles; cannot be deactivated from panel during these times, but high speed still available
  - **Auto-Timeout:** Pump automatically turns off after preset duration (up to 2 hours for low speed, less for high speed depending on spa configuration)
  - **Multi-Press Caution:** If button presses occur too quickly in succession, some may not register (minimum 500ms between presses recommended)
- **API:**
  - `bool jetsOn()` - Query if pump is currently running (any speed)
  - `void pressJets()` - Simulate button press (cycle pump state)
- **Status Polling:**
  - Pump state updated every frame cycle (~2.4ms)
  - Stable value confirmed after 3 consecutive identical frames
  - Current limitation: Display only shows on/off state, not specific speed
- **Limitations:**
  - **Speed Detection:** Current system cannot distinguish between low and high speed from display (only detects running/stopped)
  - **Auto-Run Detection:** Cannot determine if low-speed auto-run is active vs. user-initiated
  - **Timeout Tracking:** Preset timeout duration not accessible (spa controller hardware maintains this)
- **Example:**
  ```
  Initial: jetsOn() → false (off)
  Action:  pressJets()
  Result:  jetsOn() → true (pump running, speed unknown)
  Action:  pressJets() [after 500ms+]
  Result:  jetsOn() → true (pump still running at different speed)
  Action:  pressJets() [after 500ms+]
  Result:  jetsOn() → false (pump off)
  Action:  (wait up to 2 hours)
  Result:  jetsOn() → false (auto-timeout occurred)
  ```

#### Requirement FB-004: Mode Cycling
- **Description:** System SHALL support changing spa operating mode
- **Method:** Sequential button presses (Cool, then Light)
- **Sequence:** 150ms Cool press → 300ms delay → Light press
- **Cycles:** Automatic mode rotation (ECO → STANDARD → SLEEP → ECO)
- **Verification:** Confirm mode change via status polling

#### Requirement FB-005: Button Timing
- **Description:** System SHALL respect timing constraints for button presses
- **Default Duration:** 120ms per button press
- **Inter-press Delay:** Configurable (500ms for temperature changes, 500ms minimum for Jets)
- **Mode Change Delay:** 1200ms between mode cycle attempts
- **Hold Auto-Release Timeout:** 10 seconds (safety: GPIO forced LOW if release signal never received)
- **Safety Note:** Rapid button sequences may not register; minimum 500ms between presses recommended

---

### 2.6 State Management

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
  - Frame N: Temperature value (e.g., "38" = 38°C, displayed without decimals)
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

#### Requirement FE-009: User-Initiated Light State Monitoring
- **Description:** System SHALL monitor and track when spa user toggles light state at the spa display
- **Applies To:** Scenario 1 - Passive Monitoring Paradigm (see Section 2.0)
- **Detection Trigger:**
  1. User presses LIGHT button on physical spa controller remote
  2. System detects state change via display frame Bit 22
  3. Light state toggles: on → off or off → on
- **System Actions (Passive Monitoring):**
  1. **Detect Light Toggle:**
     - Monitor Bit 22 for state changes (0x00 = off, 0x01 = on)
     - Update `state.light` when stable (3-frame confirmation)
  2. **Track State:**
     - Store timestamp of last state change
     - Detect auto-timeout (no change for 4 hours = assumed off)
  3. **Publish Updates:**
     - MQTT: `spa/light: {state: true, timestamp: "2026-02-01T14:30:00Z"}`
     - REST API: GET `/api/spa/status` returns current light state
     - Trigger Home Assistant automations (if configured)
- **API Reference:**
  - `bool lightOn()` - Query current light state
- **Data Availability:**
  - Real-time: Updated every ~2.4ms (per frame cycle)
  - Stable value: After 3 consecutive identical frames (~7.2ms)
  - Published: Immediately available via API/MQTT when change detected

#### Requirement FE-010: User-Initiated Jets Pump State Monitoring
- **Description:** System SHALL monitor and track when spa user controls pump speed at the spa display
- **Applies To:** Scenario 1 - Passive Monitoring Paradigm (see Section 2.0)
- **Detection Trigger:**
  1. User presses JETS button on physical spa controller remote
  2. System detects state change via display frame Bit 21
  3. Pump state cycles: off → low speed → high speed → off (or variation per model)
- **System Actions (Passive Monitoring):**
  1. **Detect Pump State Change:**
     - Monitor Bit 21 for state transitions
     - Update `state.jets` when stable (3-frame confirmation)
     - Note: Can only detect on/off, not specific speed (hardware limitation)
  2. **Track State:**
     - Store timestamp of last state change
     - Detect auto-timeout (no change for 2 hours or less = assumed off)
     - Identify if auto-low-speed cycle (heating/filtration) vs. user-initiated
  3. **Publish Updates:**
     - MQTT: `spa/jets: {running: true, timestamp: "2026-02-01T14:30:00Z", speed: "unknown"}`
     - REST API: GET `/api/spa/status` returns current jets state
     - Trigger Home Assistant automations (if configured)
- **Limitations:**
  - Cannot distinguish between low and high speed (both report as "running")
  - Cannot determine if low-speed auto-run is active vs. user-initiated
  - Timeout duration not accessible (spa controller hardware maintains)
- **API Reference:**
  - `bool jetsOn()` - Query if pump is running (any speed)
- **Data Availability:**
  - Real-time: Updated every ~2.4ms (per frame cycle)
  - Stable value: After 3 consecutive identical frames (~7.2ms)
  - Published: Immediately available via API/MQTT when change detected

#### Requirement FE-011: User-Initiated Mode Change Monitoring
- **Description:** System SHALL monitor and track when spa user changes operating mode at the spa display
- **Applies To:** Scenario 1 - Passive Monitoring Paradigm (see Section 2.0)
- **Detection Trigger:**
  1. User presses Warm + Light buttons on physical spa controller remote
  2. System detects mode code in display (Eco, St, Sl)
  3. Display shows new mode text (one of: ECO, STANDARD, SLEEP)
- **System Actions (Passive Monitoring):**
  1. **Detect Mode Change:**
     - Monitor display text for mode patterns
     - Update `state.mode` when detected
     - Record timestamp of mode change
  2. **Track Sequence:**
     - Store mode transition history
     - Identify if manual change or scheduled transition
  3. **Publish Updates:**
     - MQTT: `spa/mode: {current: "STANDARD", previous: "ECO", timestamp: "2026-02-01T14:30:00Z"}`
     - REST API: GET `/api/spa/status` returns current mode
     - Trigger Home Assistant automations based on mode (e.g., "if mode == SLEEP, lower expected temp")
- **API Reference:**
  - `SpaMode getSpaMode()` - Query current operating mode
- **Data Availability:**
  - Real-time: Updated every ~2.4ms (per frame cycle)
  - Published: Immediately when mode change detected via MQTT/API

#### Requirement FE-012: Heater Status Monitoring
- **Description:** System SHALL monitor and track heater element activation state at the spa display
- **Applies To:** Scenario 1 - Passive Monitoring Paradigm (see Section 2.0) - Status only (no remote control)
- **Detection Trigger:**
  1. System monitors Bit 23 (heater control bit) from display frame
  2. Detects transitions: off → on or on → off
- **System Actions (Passive Monitoring):**
  1. **Detect Heater State:**
     - Monitor Bit 23 for state changes
     - Apply hysteresis: OFF requires 500ms continuous off before reporting
     - ON is immediate (responsive)
  2. **Track State:**
     - Store heater on/off timeline
     - Calculate heating duration
     - Detect over-temperature conditions (combined with temperature reading)
  3. **Publish Updates:**
     - MQTT: `spa/heater: {active: true, on_duration_ms: 45000, timestamp: "2026-02-01T14:30:00Z"}`
     - REST API: GET `/api/spa/status` includes heater state
     - Alert if combined temp + heater indicates overheat condition
- **Limitations:**
  - Status-only, no remote control available (safety constraint)
  - Can only detect on/off, not specific heating mode (high/low)
  - No direct temperature sensor reading (only spa display inference)
- **API Reference:**
  - `bool heaterOn()` - Query if heater is currently active
- **Data Availability:**
  - Real-time: Updated every ~2.4ms (per frame cycle)
  - Stable value: After 3 consecutive identical frames (~7.2ms)
  - Published: Every state change immediately via MQTT/API

---

## 2.7 Signal Quality & Noise Resilience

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
- **POST /api/button/warm:** Simulate warm press / Increase target temperature
- **POST /api/button/cool:** Simulate cool press / Decrease target temperature
- **POST /api/button/light:** Toggle spa light
- **POST /api/button/jets:** Toggle spa jets
- **POST /api/mode:** Change to specified mode

#### Web Dashboard Specifications (BalboaWebDashboard)

**Purpose:** Interactive HTML-based control interface for spa via web browser

**Access:**
- **URL:** http://[ESP_IP]/ (e.g., http://192.168.178.195)
- **Port:** 80 (HTTP)
- **Auto-refresh:** 2-second interval for status updates

**Pin Configuration:**
- **CLK:** D5 (GPIO14) - Clock signal from spa display (INPUT, interrupt-driven)
- **DATA:** D6 (GPIO12) - Data signal from spa display
- **WARM Button:** D7 (GPIO13) - Temperature increase / Warm button simulation
- **COOL Button:** D0 (GPIO16) - Temperature decrease / Cool button simulation (changed from D8 due to GPIO15 pull-down)
- **LIGHT Button:** D1 (GPIO5) - Light toggle button simulation
- **JETS Button:** D2 (GPIO4) - Jets toggle button simulation
- **LED Status:** D4 (GPIO2) - Status LED (built-in LED, inverted logic)

**Button GPIO Logic:**
- **Idle state:** OUTPUT LOW (optocoupler off → spa PCB sees GND = button not pressed)
- **Pressed state:** OUTPUT HIGH (optocoupler on → spa PCB sees 5V = button pressed)
- **Pins stay OUTPUT** at all times; never switched to INPUT

**Pin Selection Notes:**
- GPIO15 (D8) avoided: Has internal pull-down resistor, only ~1V output instead of 3.3V
- GPIO16 (D0) used for COOL: No pull-down, full 3.3V output capability

**Temperature Management:**
- **Default Target:** 26°C (when no spa data available)
- **Adjustable Range:** 20-40°C
- **Increment/Decrement:** 1°C per button press
- **WARM Button:** Increases target temperature by 1°C (max 40°C)
- **COOL Button:** Decreases target temperature by 1°C (min 20°C)
- **Persistence:** Target temperature persists until spa data received or ESP reset

**Display Format Requirements:**

*Current Water Temperature:*
- **Valid Data Available:** Display as integer without decimals (e.g., "36°C")
- **No Valid Data:** Display as "--°C" (two dashes, not a single dash)
- **Data Source:** Read from spa display via CLK/DATA lines
- **Update:** Real-time when spa connected and sending frames

*Target Temperature:*
- **Format:** Integer without decimals (e.g., "26°C")
- **Default State:** When no spa data available, show "(Programmwert)" hint in red
- **Connected State:** Remove hint when valid spa temperature data received
- **Adjustable:** Via WARM/COOL buttons in web interface or physical buttons

**LED Status Feedback:**
- **Heartbeat Mode:** 3-second interval, 100ms blink (indicates system alive)
- **Button Press Mode:** 300ms continuous blink when any button pressed
- **Logic:** Inverted (LOW = LED on, HIGH = LED off)
- **Priority:** Button press overrides heartbeat

**Button Pulse Specifications:**
- **Pulse Duration:** 120ms LOW signal
- **Pre-pulse:** 10ms HIGH
- **Post-pulse:** 10ms HIGH
- **Pin Mode:** OUTPUT during pulse, INPUT_PULLUP after pulse
- **Verification:** Measurable on oscilloscope as 120ms LOW pulse

**JSON API Response Format:**
```json
{
  "temperature": "--",  // or numeric value (integer, no decimals)
  "targetTemperature": 26,  // integer, no decimals
  "tempFromSpa": false,  // true when spa data available
  "heater": false,
  "jets": false,
  "light": false,
  "status": "Bereit",
  "mode": "ECO"
}
```

**Behavioral Requirements:**
- **RE-WD-001:** Target temperature SHALL default to 26°C on first boot
- **RE-WD-002:** Target temperature SHALL persist across web page refreshes
- **RE-WD-003:** Water temperature SHALL display "--°C" when no spa data available
- **RE-WD-004:** "(Programmwert)" hint SHALL appear when tempFromSpa is false
- **RE-WD-005:** WARM button SHALL increase target by 1°C (max 40°C)
- **RE-WD-006:** COOL button SHALL decrease target by 1°C (min 20°C)
- **RE-WD-007:** All temperatures SHALL display as integers (no decimal places)
- **RE-WD-008:** LED SHALL provide visual feedback for button presses (300ms blink)
- **RE-WD-009:** LED SHALL show heartbeat (100ms blink every 3s) when idle
- **RE-WD-010:** Button GPIO SHALL output 120ms LOW pulse measurable on oscilloscope

---

## 5. Testing Requirements

### 5.0 Testing Methodology & Quality Assurance

#### Requirement TQ-001: Test-Driven Development (TDD) Protocol
**⚠️ CRITICAL:** After every code change, the following MUST be executed:

1. **Unit Tests Execution**
   - Command: `make test` or `cd /home/markus/maker-sachen/whirlpool/Balboa-GS100 && make test`
   - All 10+ unit tests MUST pass (100% success rate)
   - Test failures block code commits
   - Test coverage: minimum 80% of core functions

2. **Code Compilation Verification**
   - Command: `platformio run --environment d1_mini`
   - Zero compilation errors (warnings acceptable)
   - Zero linking errors
   - Firmware size tracking (currently 281 KB / 1044 KB available)

3. **Functional Testing Requirement** ⚠️ **MANDATORY**
   - **After EVERY code change**, both NEW and EXISTING functionality MUST be tested
   - **New features:** Verify the new functionality works as specified
   - **Existing features:** Verify no regression - all previously working features still work
   - **Test methods:**
     - Manual testing via Serial Monitor for serial commands
     - Web interface testing for WebDashboard features
     - Oscilloscope verification for GPIO signals
     - Button press verification (all buttons must respond)
     - Temperature display verification (correct format and values)
   - **Exception:** Testing may ONLY be skipped if explicitly stated "do not test"
   - **Consequence:** Untested code changes are considered incomplete and SHALL NOT be committed
   - Build must complete in <10 seconds

3. **Hardware Validation (if ESP connected)**
   - Command: `python3 run_tests.py`
   - All 12 automated hardware tests MUST pass
   - Serial communication verified
   - Test results logged to `test_results.json`
   - Success rate: 100% (12/12 passing)

4. **Integration Test Suite**
   - Command: `python3 verify_hardware.py`
   - Quick smoke test (< 1 minute)
   - Tests: STATUS, FRAME injection, SCENARIO:1, INFO
   - Success criteria: all commands respond correctly
   - Output format validation (JSON compatible)

#### Requirement TQ-002: Test Coverage Requirements

| Component | Minimum Coverage | Status |
|-----------|------------------|--------|
| 7-Segment Decoder | 95% | ✅ |
| Temperature Detection | 90% | ✅ |
| Frame Validation | 100% | ✅ |
| State Management | 85% | ✅ |
| Callback System | 80% | ✅ |
| Error Handling | 85% | ✅ |
| Integration Tests | 75% | ✅ |

**When to run full suite vs. smoke test:**
- **Full Suite** (1-2 min): Before committing code to version control
- **Smoke Test** (30 sec): After every file save for quick feedback
- **Regression Tests** (weekly): Before releasing new version

#### Requirement TQ-003: Test Quality Gates

**Code Change Approval Checklist:**

```
[ ] Unit tests pass (make test → 0 failures)
[ ] Compilation succeeds (platformio run → BUILD SUCCESSFUL)
[ ] No new compiler warnings introduced
[ ] Hardware tests pass (python3 run_tests.py → 12/12)
[ ] Code follows project style guide
[ ] Comments updated if behavior changed
[ ] CHANGELOG.md updated
[ ] Test results logged (test_results.json created)
```

**Commit Policy:**
- NO code commits allowed if tests fail
- Every commit must include related test updates
- If adding feature X, must add test for feature X
- If fixing bug Y, must add regression test for bug Y

#### Requirement TQ-004: Regression Testing

**Automated Regression Suite** runs on every build:
- 6 test scenarios (SCENARIO:1 through SCENARIO:6)
- 3 frame injection tests with known outputs
- 2 system command tests (STATUS, INFO, HELP)
- 1 error handling test
- **Target:** 100% pass rate, always

**Test Results Archive:**
- Location: `/home/markus/maker-sachen/whirlpool/Balboa-GS100/test_results/`
- Retained: Last 100 test runs
- Used for: Trend analysis, regression detection
- Format: JSON with timestamp and detailed metrics

#### Requirement TQ-005: Performance Benchmarking

**Performance Regression Tests:**

| Metric | Target | Alert If |
|--------|--------|----------|
| Frame processing latency | <5ms | >10ms |
| Button response time | <10ms | >20ms |
| ISR duration | <5µs | >10µs |
| Memory usage | <50% | >70% |
| WiFi reconnection | <5s | >10s |
| MQTT publish latency | <100ms | >200ms |

**Benchmark execution:**
- Command: `python3 run_tests.py --benchmark`
- Output: Performance metrics with historical comparison
- CI/CD Integration: Alerts if metrics regress

#### Requirement TQ-006: Test Automation Integration

**Continuous Integration (CI) Pipeline:**

```
1. Code pushed to repository
   ↓
2. Automated Tests Triggered
   ├─ Unit tests (make test)
   ├─ Compilation check (platformio run)
   ├─ Code style check (clang-format)
   └─ Test coverage analysis
   ↓
3. Results Published
   ├─ Build status badge
   ├─ Test coverage report
   ├─ Performance trend chart
   └─ Issues logged if failures
   ↓
4. Merge Decision
   ├─ Auto-merge if ALL pass
   ├─ Manual review if tests warning
   └─ Auto-reject if tests FAIL
```

**Tools:** PlatformIO CI, GitHub Actions, Codecov

---

### 5.1 Unit Testing

#### UT-001: 7-Segment Decoder
- Test all supported character encodings
- Verify unknown pattern handling
- Test character lookup performance
- **Test File:** test/test_balboa_interface.cpp
- **Status:** ✅ 10/10 tests passing

#### UT-002: Temperature Detection
- Valid temperature display formats
- Invalid/non-numeric displays
- Edge cases (0°C, 99°C)
- **Test File:** test/test_balboa_interface.cpp
- **Status:** ✅ 10/10 tests passing

#### UT-003: Mode Detection
- All three modes recognized
- Unknown mode handling
- Mode transitions
- **Test File:** test/test_balboa_interface.cpp
- **Status:** ✅ 10/10 tests passing

#### UT-004: Frame Validation [NEW]
- **Requirement:** Frame checksum validation must pass before processing
- **Test Method:** Inject invalid frames and verify rejection
- **Expected Result:** Invalid frames discarded, no state change
- **Test File:** test/test_balboa_interface.cpp

#### UT-005: Callback System [NEW]
- **Requirement:** Temperature, Light, Jets, Heater callbacks must trigger
- **Test Method:** Inject frames with state changes and verify callbacks fire
- **Expected Result:** Callbacks invoked with correct values
- **Test File:** test/test_balboa_interface.cpp

#### UT-006: State Persistence [NEW]
- **Requirement:** State updates must persist across multiple frames
- **Test Method:** Inject sequence of frames and verify state consistency
- **Expected Result:** State remains consistent throughout sequence
- **Test File:** test/test_balboa_interface.cpp

### 5.2 Integration Testing

#### IT-001: Clock ISR Processing
- 24-bit frame assembly correctness
- Cycle boundary detection
- Interrupt timing validation
- **Test File:** test/test_balboa_interface.cpp
- **Hardware:** ESP8266 required
- **Status:** ✅ Working on hardware

#### IT-002: Button Control
- GPIO state changes verified
- Timing accuracy checked
- Multiple button sequences
- **Test File:** test/test_balboa_interface.cpp
- **Hardware:** ESP8266 required
- **Status:** ✅ Working on hardware

#### IT-003: WiFi Integration [NEW]
- **Requirement:** WiFi module must connect and maintain connection
- **Test Method:** `python3 run_tests.py --wifi`
- **Expected Result:** WiFi connected, MQTT (if enabled) connected
- **Success Criteria:** 100% WiFi availability over 5 minutes
- **Prerequisite:** config.h updated with WiFi credentials

#### IT-004: Web Dashboard [NEW]
- **Requirement:** Web server must respond to HTTP requests
- **Test Method:** `curl http://[ESP_IP]/` and verify HTML response
- **Expected Result:** 200 OK, valid HTML, all controls functional
- **Success Criteria:** Page loads in <1 second, JSON API responds

#### IT-005: Test Mode Serial Commands [NEW]
- **Requirement:** All test mode commands must work via Serial
- **Test Method:** `python3 verify_hardware.py`
- **Expected Result:** HELP, STATUS, INFO, FRAME, SCENARIO all respond
- **Success Criteria:** 100% command success rate

### 5.3 System Testing

#### ST-001: End-to-End Control
- Remote button press → spa response
- Temperature setting → button sequence
- Mode cycling → status verification
- **Test File:** examples/TestMode_SerialAndWeb.ino
- **Hardware:** ESP8266 + Balboa controller (optional)

#### ST-002: Reliability [NEW]
- **Requirement:** System must maintain 99.9% uptime
- **Test Method:** Run for 24 hours, monitor state changes
- **Expected Result:** No unplanned resets, no dropped frames
- **Monitoring:** Log to MQTT/API for analysis
- **Success Criteria:** Zero crashes, <0.1% frame loss

#### ST-003: Stress Testing [NEW]
- **Requirement:** System must handle rapid commands
- **Test Method:** Inject 100 frames/second for 60 seconds
- **Expected Result:** All frames processed, no buffer overflow
- **Success Criteria:** <1% frame loss, system remains responsive

#### ST-004: WiFi Resilience [NEW]
- **Requirement:** System must recover from WiFi loss
- **Test Method:** Simulate WiFi disconnect, monitor reconnection
- **Expected Result:** Auto-reconnect within 5 seconds
- **Success Criteria:** Recovery successful, no data loss

---

## 5.4 Automated Test Execution [NEW]

### Test Commands

```bash
# Run all tests (unit + hardware if available)
make test
python3 run_tests.py

# Quick smoke test
python3 verify_hardware.py

# Test with specific focus
make test-unit          # Unit tests only
make test-integration   # Integration tests
make test-system        # System tests

# Generate test report
python3 run_tests.py --report

# Benchmark performance
python3 run_tests.py --benchmark
```

### Test Results Interpretation

**Green (✓ PASS):** All checks passed, code ready for commit
**Yellow (⚠ WARNING):** Tests passed but performance degraded
**Red (✗ FAIL):** Tests failed, code NOT ready for commit

### Continuous Integration

- **On commit:** Automatic test run (takes ~2 min)
- **On PR:** Required status check (must pass)
- **Scheduled:** Nightly regression test (full suite)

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

