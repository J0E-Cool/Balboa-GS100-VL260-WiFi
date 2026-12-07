# Changelog / Änderungsprotokoll

All notable changes to this project will be documented in this file.

## [1.0.6] - 2026-12-07

### Fixed / Behoben
- MQTT-Kommandos werden in den ersten drei Sekunden nach einem Reconnect verworfen, damit alte/retained Sollwerte keine physischen Tastensequenzen auslösen

## [1.0.5] - 2026-12-07

### Fixed / Behoben
- Initialer Zieltemperaturwert wird nach ausreichend stabilen Spa-Frames aus der Anzeige übernommen statt bis zur ersten Bedienung bei 26°C zu bleiben

## [1.0.4] - 2026-12-07

### Fixed / Behoben
- MQTT-Befehle deaktivieren den Web-Button-Callback nicht mehr; Web- und MQTT-Steuerung bleiben gleichzeitig aktiv

## [1.0.3] - 2026-12-06

### Added / Hinzugefügt
- Passwortgeschützte ArduinoOTA-Firmwareupdates mit mDNS-Hostname
- `upload_ota.sh` für Build und WLAN-Upload des Produktions- oder Testgeräts

## [1.0.2] - 2026-12-06

### Added / Hinzugefügt
- Sichtbare Firmware-Version im Web-Dashboard
- Isoliertes `test_d1_mini`-Buildprofil mit separaten MQTT-Topics und Home-Assistant-Entitäten

### Fixed / Behoben
- HA-Temperatursollwert wird sofort einmal veröffentlicht; Zwischenwerte einer Tastensequenz werden unterdrückt

## [1.0.1] - 2026-12-06

### Added / Hinzugefügt
- Firmware-Version in Bootlog, Serial-`INFO`, `/api/status` und Home Assistant Auto-Discovery

### Fixed / Behoben
- MQTT-Client-ID verwendet jetzt die ESP-Chip-ID, damit mehrere Geräte sich nicht gegenseitig vom Broker trennen
- Fehlerhafte MQTT-Broker-URLs und unvollständige Zugangsdaten werden in der WebUI abgelehnt

## [1.0.0] - 2026-03-08

### Added / Hinzugefügt
- **MQTT integration** with Home Assistant Auto-Discovery (8 entities: climate, 2 switches, binary sensor, 3 sensors, select)
- **WebUI MQTT configuration** page (`/mqtt`) with LittleFS persistence — no hardcoded broker settings needed
- **Passive mode detection**: ECO/SLEEP recognized from display text ("Ec"/"SL"), STANDARD inferred after 30s of temperature-only display
- **Temperature staleness timer** (15s): marks temperature as stale when no temperature frames are received
- **Temperature trust threshold** (10 frames): prevents boot noise from triggering false temperature readings
- **Stale temperature display**: last known temperature shown in orange with `~` prefix in WebUI
- **Set-mode (blink) detection**: alternating blank/temperature frames detected and correctly interpreted as target temperature, not actual temperature
- **7-segment display decoder** with full character set (numbers, uppercase, lowercase letters)
- **Heater hysteresis**: debounced heater state with 500ms off-delay to prevent flickering
- **WiFi Provisioning** via captive portal (WiFiManager)
- **WebUI Dashboard** with real-time temperature, target, display, mode, and button controls
- **Serial Test Mode** for frame injection and debugging without hardware

### Hardware
- ESP8266 Wemos D1 mini
- Balboa GS100 / VL260 display protocol (24-bit frames at ~50 fps)
- Optocoupler-based button control (WARM, COOL, LIGHT, JETS)
- Signal capture via CLK/DATA lines from VL260 display connector
