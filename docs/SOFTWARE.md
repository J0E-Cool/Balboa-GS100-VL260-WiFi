# Software-Architektur / Software Architecture

[English](#english) | [Deutsch](#deutsch)

---

## Deutsch

### Modul-Übersicht

```
┌─────────────────────────────────────────────────────────┐
│                       main.cpp                          │
│              Orchestrierung & Callbacks                 │
├──────────┬──────────┬──────────┬──────────┬─────────────┤
│ VL260    │ Web      │ MQTT     │ WiFi     │ TestMode    │
│Interface │Dashboard │ + HA     │Provision.│ (Debug)     │
│          │          │Discovery │          │             │
├──────────┼──────────┼──────────┼──────────┼─────────────┤
│ ISR      │ HTTP     │PubSub    │WiFi      │ Serial      │
│ 7-Seg    │ Server   │Client    │Manager   │ CLI         │
│ GPIO     │ REST API │LittleFS  │Captive   │ Frame       │
│          │ HTML/JS  │          │Portal    │ Injection   │
└──────────┴──────────┴──────────┴──────────┴─────────────┘
     ▲            ▲         ▲          ▲           ▲
     │            │         │          │           │
  Hardware     Browser    HA/MQTT   Smartphone   Serial
  (VL260)                 Broker    (WiFi Setup) Monitor
```

### Module im Detail

#### 1. Balboa_VL260_Interface (Kern-Treiber)

**Datei:** `src/Balboa_VL260_Interface.h/.cpp`

Der Hardware-Treiber — liest das VL260-Display-Protokoll und steuert die Tasten.

**Frame-Verarbeitung:**
1. **ISR (Interrupt Service Routine):** Clock-Flanke auf D5 löst Frame-Erfassung aus
2. **Frame-Lücken-Erkennung:** >3000µs Pause = neuer Frame beginnt
3. **Bit-Sammlung:** 24 Bits werden in Buffer geschrieben
4. **Frame-Validierung:** Prüfsumme (CHECKSUM_MASK = 0x4B, erwarteter Wert 0x00)
5. **Stabilitäts-Filter:** 3 aufeinanderfolgende identische Frames = stabil (STABLE_THRESHOLD = 3)

**Temperatur-Logik:**
- 7-Segment-Dekodierung der Ziffern → Temperatur in °C
- **Staleness-Timer:** Wenn 15 Sekunden keine Temperatur empfangen → `temperatureFromSpa = false`
- **Trust-Threshold:** Erst nach 10 aufeinanderfolgenden stabilen Temperatur-Frames wird `temperatureFromSpa = true` gesetzt (verhindert Boot-Rauschen)
- Bereich: 26–40°C (manuelle Zieltemperatur)

**Modus-Erkennung (passiv):**
- "Ec" im Display → ECO
- "SL" im Display → SLEEP ("5L" wird automatisch zu "SL" konvertiert)
- 30 Sekunden nur Temperatur sichtbar → STANDARD (Elimination)
- Kein aktives Abfragen beim Boot (war schädlich)

**Set-Mode-Erkennung (Solltemperatur-Änderung):**
- Blank-Frames (0x00 in p2/p3) wechseln sich mit Temperatur-Frames ab = Blinken
- `SET_MODE_TIMEOUT_MS = 2000`: Wenn >2s kein Blank → Set-Mode beendet
- Solltemperatur wird nur aus dem Blink-Muster gelesen, nie mit der Ist-Temperatur verwechselt

**Heizungs-Hysterese:**
- `HEATER_OFF_TIMEOUT_MS = 500`: Heizung wird erst nach 500ms als AUS gemeldet
- Verhindert falsches Flackern des Heizungsstatus

**Tasten-Steuerung:**
- Kurzdruck: `pressButton(pin, 120ms)` — GPIO HIGH für 120ms
- Langdruck: `holdWarm(true/false)`, `holdCool(true/false)` — für kontinuierliche Änderung
- Sicherheits-Timeout: `BUTTON_HOLD_TIMEOUT_MS = 10000` (10s Auto-Release)

**Callbacks:**
```cpp
onTemperatureChanged(float)       // Temperatur geändert
onLightStateChanged(bool)         // Licht ein/aus
onJetsStateChanged(bool)          // Jets ein/aus
onHeaterStateChanged(bool)        // Heizung ein/aus
onStatusMessageChanged(String)    // Fehlercode geändert
onDisplayTextChanged(String)      // Display-Text geändert
onModeChanged(SpaMode)            // Modus geändert
onManualTargetTempChanged(int)    // Zieltemperatur manuell geändert
```

#### 2. Balboa_MQTT (Home Assistant Integration)

**Datei:** `src/Balboa_MQTT.h/.cpp`

MQTT-Client mit Home Assistant Auto-Discovery und LittleFS Config-Speicherung.

**Konfiguration:**
- Broker-Adresse, Port, User, Passwort werden in LittleFS gespeichert (`/mqtt_config.json`)
- Kein Hardcoding nötig — alles über WebUI konfigurierbar
- `begin()` lädt Konfiguration automatisch und verbindet, falls vorhanden

**HA Auto-Discovery (8 Entitäten):**

| Komponente | Object-ID | Funktion |
|------------|-----------|----------|
| climate | whirlpool | Thermostat (26–40°C) |
| switch | spa_light | Licht ein/aus |
| switch | spa_jets | Jets ein/aus |
| binary_sensor | spa_heater | Heizungsstatus |
| sensor | spa_mode | Aktueller Modus |
| select | spa_mode_select | Modus-Auswahl (ECO/STANDARD/SLEEP) |
| sensor | spa_display | Display-Rohtext |
| sensor | spa_temperature | Wassertemperatur |

**Topics:**
- State: `balboa/state/{temperature,target_temp,heater,jets,light,mode,display,status}`
- Commands: `balboa/cmd/{target_temp,light,jets,mode}/set`
- Discovery: `homeassistant/{component}/balboa_spa_{objectId}/config`

**Reconnect:** Alle 5 Sekunden bei Verbindungsverlust (`RECONNECT_INTERVAL_MS = 5000`)

#### 3. Balboa_WebDashboard (Web-Oberfläche)

**Datei:** `src/Balboa_WebDashboard.h/.cpp`

HTTP-Server mit Dashboard und REST-API.

**Routen:**
| Route | Methode | Funktion |
|-------|---------|----------|
| `/` | GET | Dashboard (HTML mit JavaScript) |
| `/api/status` | GET | Aktueller Status als JSON |
| `/api/button/{name}` | GET | Taste drücken (WARM, COOL, LIGHT, JETS, MODE_*) |
| `/mqtt` | GET | MQTT-Konfigurationsseite |
| `/api/mqtt/config` | GET | MQTT-Konfiguration als JSON |
| `/api/mqtt/config` | POST | MQTT-Konfiguration speichern |

**Dashboard-Features:**
- Drei Anzeigeboxen: Temperatur, Zieltemperatur, Display-Text
- Farb-Kodierung: Blau = Live, Orange = Veraltet (~Prefix), Grau = Nicht empfangen (--)
- Tasten: WARM, COOL, LIGHT, JETS, Modus-Auswahl (ECO/STANDARD/SLEEP)
- Automatische Aktualisierung alle 2 Sekunden via `/api/status`
- MQTT-Konfigurationslink

**JSON-API (`/api/status`):**
```json
{
  "temperature": 29,
  "targetTemp": 26,
  "heater": false,
  "jets": false,
  "light": false,
  "mode": "ECO",
  "status": "",
  "hwDisplay": "29",
  "tempFromSpa": true
}
```

#### 4. Balboa_WiFiProvisioning (WiFi-Einrichtung)

**Datei:** `src/Balboa_WiFiProvisioning.h/.cpp`

WiFi Captive Portal via WiFiManager.

- **Erster Start:** ESP erstellt WLAN "BalboaSpa-Setup"
- Smartphone verbindet sich → Konfigurationsseite öffnet automatisch
- SSID + Passwort eingeben → ESP verbindet sich mit dem Heimnetzwerk
- Zugangsdaten werden im Flash gespeichert — kein erneutes Einrichten nötig
- `resetCredentials()` löscht gespeicherte Daten für Neukonfiguration

#### 5. Balboa_TestMode (Debug-Interface)

**Datei:** `src/Balboa_TestMode.h/.cpp`

Serielles Test-Interface für Entwicklung und Debugging ohne Hardware.

**Befehle:**
- `FRAME:0xHHHHHH` — Einzelnen Frame injizieren
- `SCENARIO:N` — Vordefiniertes Szenario abspielen (1–6)
- `STATUS` — Aktuellen Status anzeigen
- `HELP` — Alle Befehle anzeigen

#### 6. main.cpp (Orchestrierung)

**Datei:** `src/main.cpp`

Verbindet alle Module und verwaltet Callbacks.

**Initialisierungsreihenfolge in `setup()`:**
1. `spa.begin()` — VL260-Interface starten (ISR registrieren)
2. `testMode.begin()` — Serielles Test-Interface
3. `wifiProvisioning.begin()` — WiFi Captive Portal
4. `dashboard.begin()` — HTTP-Server starten
5. `mqttClient.begin()` — MQTT initialisieren (Config laden, verbinden)
6. Callbacks verdrahten (Spa → Dashboard + MQTT)

**Datenfluss:**
```
VL260 Hardware ──ISR──► spa.loop() ──Callbacks──► dashboard.setXxx()
                                               └► mqttClient.publishXxx()

WebUI Buttons ──HTTP──► dashboard.onButtonPress ──► spa.pressXxx()
HA Commands   ──MQTT──► mqttClient.onCommand    ──► spa.pressXxx()
```

**MQTT-Kommando-Handler:**
- `TARGET_TEMP:XX` → Berechnet Differenz, drückt WARM/COOL N-mal mit 300ms Verzögerung
- `LIGHT`, `JETS` → Direkter Tastendruck
- `MODE_ECO`, `MODE_STANDARD`, `MODE_SLEEP` → Modus setzen

### Wichtige Konstanten

| Konstante | Wert | Bedeutung |
|-----------|------|-----------|
| DISPLAY_BITS | 24 | Bits pro Frame |
| FRAME_GAP_US | 3000 | µs Frame-Lücke |
| STABLE_THRESHOLD | 3 | Frames für Stabilität |
| HEATER_OFF_TIMEOUT_MS | 500 | ms Heizungs-Hysterese |
| SET_MODE_TIMEOUT_MS | 2000 | ms Set-Mode-Timeout |
| PASSIVE_STD_TIMEOUT_MS | 30000 | ms bis STANDARD-Inferenz |
| TEMP_STALE_TIMEOUT_MS | 15000 | ms Temperatur-Staleness |
| TEMP_TRUST_THRESHOLD | 10 | Frames bevor Temp vertraut |
| BUTTON_HOLD_TIMEOUT_MS | 10000 | ms Sicherheits-Release |
| CHECKSUM_MASK | 0x4B | Prüfsummen-Bitmaske |
| RECONNECT_INTERVAL_MS | 5000 | ms MQTT Reconnect |
| HEARTBEAT_INTERVAL | 3000 | ms Pause zwischen Heartbeat-Blinks |
| HEARTBEAT_BLINK | 100 | ms Dauer des Heartbeat-Blinks |
| BUTTON_BLINK_DURATION | 300 | ms LED-Blink bei Tastendruck |

### Status-LED / Heartbeat

Die eingebaute LED des Wemos D1 Mini (D4 / GPIO2 = `LED_BUILTIN`) wird als System-Heartbeat genutzt:

- **Heartbeat:** Alle 3 Sekunden ein kurzes 100ms-Blinken → System läuft normal
- **Tastendruck:** 300ms-Blink wenn eine Taste simuliert wird (Warm/Cool/Light/Jets)
- **Invertierte Logik:** `LOW = LED an`, `HIGH = LED aus` (ESP8266-Standard)

**Warum D4/GPIO2 und nicht für Buttons?**

D4/GPIO2 hat auf dem ESP8266 eine Sonderfunktion beim Bootvorgang: Der Pin muss beim Start **HIGH** sein – wird er beim Einschalten LOW gezogen, wechselt der ESP8266 in den UART-Flash-Programmiermodus und startet nicht normal. Die Optokoppler-Ausgänge haben 5kΩ Pull-Ups auf 5V und werden LOW wenn aktiv – das würde beim Einschalten zuverlässig einen Fehlboot auslösen. Deshalb ist D4 bewusst **nicht** für Tastensignale belegt und wird stattdessen als Status-LED verwendet.

---

## English

### Module Overview

```
┌─────────────────────────────────────────────────────────┐
│                       main.cpp                          │
│               Orchestration & Callbacks                 │
├──────────┬──────────┬──────────┬──────────┬─────────────┤
│ VL260    │ Web      │ MQTT     │ WiFi     │ TestMode    │
│Interface │Dashboard │ + HA     │Provision.│ (Debug)     │
│          │          │Discovery │          │             │
├──────────┼──────────┼──────────┼──────────┼─────────────┤
│ ISR      │ HTTP     │PubSub    │WiFi      │ Serial      │
│ 7-Seg    │ Server   │Client    │Manager   │ CLI         │
│ GPIO     │ REST API │LittleFS  │Captive   │ Frame       │
│          │ HTML/JS  │          │Portal    │ Injection   │
└──────────┴──────────┴──────────┴──────────┴─────────────┘
     ▲            ▲         ▲          ▲           ▲
     │            │         │          │           │
  Hardware     Browser    HA/MQTT   Smartphone   Serial
  (VL260)                 Broker    (WiFi Setup) Monitor
```

### Modules in Detail

#### 1. Balboa_VL260_Interface (Core Driver)

**File:** `src/Balboa_VL260_Interface.h/.cpp`

The hardware driver — reads the VL260 display protocol and controls buttons.

**Frame Processing Pipeline:**
1. **ISR (Interrupt Service Routine):** Clock edge on D5 triggers frame capture
2. **Frame gap detection:** >3000µs pause = new frame begins
3. **Bit collection:** 24 bits written to buffer
4. **Frame validation:** Checksum (CHECKSUM_MASK = 0x4B, expected value 0x00)
5. **Stability filter:** 3 consecutive identical frames = stable (STABLE_THRESHOLD = 3)

**Temperature Logic:**
- 7-segment decoding of digits → temperature in °C
- **Staleness timer:** If no temperature received for 15 seconds → `temperatureFromSpa = false`
- **Trust threshold:** Only after 10 consecutive stable temperature frames is `temperatureFromSpa = true` (prevents boot noise)
- Range: 26–40°C (manual target temperature)

**Mode Detection (passive):**
- "Ec" on display → ECO
- "SL" on display → SLEEP ("5L" automatically converted to "SL")
- 30 seconds of only temperature visible → STANDARD (by elimination)
- No active querying at boot (was harmful)

**Set-Mode Detection (target temperature change):**
- Blank frames (0x00 in p2/p3) alternating with temperature frames = blinking
- `SET_MODE_TIMEOUT_MS = 2000`: If >2s no blank → set mode ended
- Target temperature is only read from blink pattern, never confused with actual temperature

**Heater Hysteresis:**
- `HEATER_OFF_TIMEOUT_MS = 500`: Heater only reported as OFF after 500ms
- Prevents false flickering of heater status

**Button Control:**
- Short press: `pressButton(pin, 120ms)` — GPIO HIGH for 120ms
- Long press: `holdWarm(true/false)`, `holdCool(true/false)` — for continuous adjustment
- Safety timeout: `BUTTON_HOLD_TIMEOUT_MS = 10000` (10s auto-release)

**Callbacks:**
```cpp
onTemperatureChanged(float)       // Temperature changed
onLightStateChanged(bool)         // Light on/off
onJetsStateChanged(bool)          // Jets on/off
onHeaterStateChanged(bool)        // Heater on/off
onStatusMessageChanged(String)    // Error code changed
onDisplayTextChanged(String)      // Display text changed
onModeChanged(SpaMode)            // Mode changed
onManualTargetTempChanged(int)    // Target temp manually changed
```

#### 2. Balboa_MQTT (Home Assistant Integration)

**File:** `src/Balboa_MQTT.h/.cpp`

MQTT client with Home Assistant Auto-Discovery and LittleFS config storage.

**Configuration:**
- Broker address, port, user, password stored in LittleFS (`/mqtt_config.json`)
- No hardcoding needed — everything configurable via WebUI
- `begin()` automatically loads config and connects if available

**HA Auto-Discovery (8 entities):**

| Component | Object ID | Function |
|-----------|-----------|----------|
| climate | whirlpool | Thermostat (26–40°C) |
| switch | spa_light | Light on/off |
| switch | spa_jets | Jets on/off |
| binary_sensor | spa_heater | Heater status |
| sensor | spa_mode | Current mode |
| select | spa_mode_select | Mode selection (ECO/STANDARD/SLEEP) |
| sensor | spa_display | Raw display text |
| sensor | spa_temperature | Water temperature |

**Topics:**
- State: `balboa/state/{temperature,target_temp,heater,jets,light,mode,display,status}`
- Commands: `balboa/cmd/{target_temp,light,jets,mode}/set`
- Discovery: `homeassistant/{component}/balboa_spa_{objectId}/config`

**Reconnect:** Every 5 seconds on connection loss (`RECONNECT_INTERVAL_MS = 5000`)

#### 3. Balboa_WebDashboard (Web Interface)

**File:** `src/Balboa_WebDashboard.h/.cpp`

HTTP server with dashboard and REST API.

**Routes:**
| Route | Method | Function |
|-------|--------|----------|
| `/` | GET | Dashboard (HTML with JavaScript) |
| `/api/status` | GET | Current status as JSON |
| `/api/button/{name}` | GET | Press button (WARM, COOL, LIGHT, JETS, MODE_*) |
| `/mqtt` | GET | MQTT configuration page |
| `/api/mqtt/config` | GET | MQTT configuration as JSON |
| `/api/mqtt/config` | POST | Save MQTT configuration |

**Dashboard Features:**
- Three display boxes: Temperature, Target temperature, Display text
- Color coding: Blue = Live, Orange = Stale (~ prefix), Gray = Never received (--)
- Buttons: WARM, COOL, LIGHT, JETS, Mode selection (ECO/STANDARD/SLEEP)
- Auto-refresh every 2 seconds via `/api/status`
- MQTT configuration link

**JSON API (`/api/status`):**
```json
{
  "temperature": 29,
  "targetTemp": 26,
  "heater": false,
  "jets": false,
  "light": false,
  "mode": "ECO",
  "status": "",
  "hwDisplay": "29",
  "tempFromSpa": true
}
```

#### 4. Balboa_WiFiProvisioning (WiFi Setup)

**File:** `src/Balboa_WiFiProvisioning.h/.cpp`

WiFi captive portal via WiFiManager.

- **First boot:** ESP creates WiFi network "BalboaSpa-Setup"
- Smartphone connects → configuration page opens automatically
- Enter SSID + password → ESP connects to home network
- Credentials stored in flash — no reconfiguration needed
- `resetCredentials()` clears stored data for reconfiguration

#### 5. Balboa_TestMode (Debug Interface)

**File:** `src/Balboa_TestMode.h/.cpp`

Serial test interface for development and debugging without hardware.

**Commands:**
- `FRAME:0xHHHHHH` — Inject single frame
- `SCENARIO:N` — Play predefined scenario (1–6)
- `STATUS` — Show current status
- `HELP` — Show all commands

#### 6. main.cpp (Orchestration)

**File:** `src/main.cpp`

Connects all modules and manages callbacks.

**Initialization order in `setup()`:**
1. `spa.begin()` — Start VL260 interface (register ISR)
2. `testMode.begin()` — Serial test interface
3. `wifiProvisioning.begin()` — WiFi captive portal
4. `dashboard.begin()` — Start HTTP server
5. `mqttClient.begin()` — Initialize MQTT (load config, connect)
6. Wire callbacks (Spa → Dashboard + MQTT)

**Data Flow:**
```
VL260 Hardware ──ISR──► spa.loop() ──Callbacks──► dashboard.setXxx()
                                               └► mqttClient.publishXxx()

WebUI Buttons ──HTTP──► dashboard.onButtonPress ──► spa.pressXxx()
HA Commands   ──MQTT──► mqttClient.onCommand    ──► spa.pressXxx()
```

**MQTT Command Handler:**
- `TARGET_TEMP:XX` → Calculates difference, presses WARM/COOL N times with 300ms delay
- `LIGHT`, `JETS` → Direct button press
- `MODE_ECO`, `MODE_STANDARD`, `MODE_SLEEP` → Set mode

### Key Constants

| Constant | Value | Purpose |
|----------|-------|---------|
| DISPLAY_BITS | 24 | Bits per frame |
| FRAME_GAP_US | 3000 | µs frame gap |
| STABLE_THRESHOLD | 3 | Frames for stability |
| HEATER_OFF_TIMEOUT_MS | 500 | ms heater hysteresis |
| SET_MODE_TIMEOUT_MS | 2000 | ms set-mode timeout |
| PASSIVE_STD_TIMEOUT_MS | 30000 | ms until STANDARD inference |
| TEMP_STALE_TIMEOUT_MS | 15000 | ms temperature staleness |
| TEMP_TRUST_THRESHOLD | 10 | Frames before temp trusted |
| BUTTON_HOLD_TIMEOUT_MS | 10000 | ms safety release |
| CHECKSUM_MASK | 0x4B | Checksum bit mask |
| RECONNECT_INTERVAL_MS | 5000 | ms MQTT reconnect |
| HEARTBEAT_INTERVAL | 3000 | ms pause between heartbeat blinks |
| HEARTBEAT_BLINK | 100 | ms duration of heartbeat blink |
| BUTTON_BLINK_DURATION | 300 | ms LED blink on button press |

### Status LED / Heartbeat

The Wemos D1 Mini's built-in LED (D4 / GPIO2 = `LED_BUILTIN`) is used as a system heartbeat:

- **Heartbeat:** Short 100ms blink every 3 seconds → system running normally
- **Button press:** 300ms blink whenever a button is simulated (Warm/Cool/Light/Jets)
- **Inverted logic:** `LOW = LED on`, `HIGH = LED off` (ESP8266 standard)

**Why D4/GPIO2 and not for buttons?**

D4/GPIO2 has a special boot-time function on the ESP8266: the pin must be **HIGH** during power-up — if it is pulled LOW at startup, the ESP8266 enters UART flash programming mode and does not boot normally. The optocoupler outputs have 5kΩ pull-ups to 5V and go LOW when active, which would reliably trigger a failed boot on every power-on. D4 is therefore deliberately **not** used for button signals and serves as the status LED instead.
