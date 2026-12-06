# Balboa GS100 / VL260 WiFi Control System

ESP8266-basierte WiFi-Steuerung für Balboa Whirlpool-Controller (GS100/VL260) mit Home Assistant Integration.

ESP8266-based WiFi control for Balboa spa controllers (GS100/VL260) with Home Assistant integration.

<img src="extras/docs/balboa-gs100.jpg" width="350"> <img src="extras/docs/VL260.jpg" width="350">

---

## Deutsch

### Übersicht

Dieses System ermöglicht die **Fernsteuerung und Überwachung** eines Balboa Whirlpools über WLAN. Ein ESP8266 (Wemos D1 mini) liest die Display-Signale des VL260-Bedienfelds und steuert die Tasten über Optokoppler.

**Features:**
- Echtzeit-Temperaturanzeige und -Steuerung (26–40°C)
- Modus-Steuerung (ECO / STANDARD / SLEEP)
- Licht- und Jets-Steuerung
- Heizungsstatus-Überwachung
- Web-Dashboard mit Live-Anzeige
- **MQTT mit Home Assistant Auto-Discovery** — automatische Geräte-Erkennung
- MQTT-Broker über WebUI konfigurierbar (kein Hardcoding)
- WiFi-Konfiguration über Captive Portal (keine Quellcode-Änderung nötig)

### Schnellstart

1. **Hardware aufbauen** → siehe [HARDWARE.md](docs/HARDWARE.md)
2. **Firmware flashen:**
   ```bash
   cp src/config.h.example src/config.h
   pio run -e d1_mini -t upload
   ```
3. **WiFi konfigurieren:** ESP startet ein WLAN "BalboaSpa-Setup" → verbinden → Zugangsdaten eingeben
4. **Web-Dashboard öffnen:** `http://<ESP-IP>/`
5. **MQTT einrichten:** `http://<ESP-IP>/mqtt` → Broker-IP eingeben

### Firmware über WLAN aktualisieren

Die OTA-fähige Firmware muss **einmalig per USB** installiert werden. Danach `OTA_PASSWORD` privat in `src/config.h` setzen und verwenden:

```bash
./upload_ota.sh d1_mini 192.168.178.38
```

Das Skript baut die Firmware und lädt sie passwortgeschützt über WLAN hoch. Für das isolierte Testgerät: `./upload_ota.sh test_d1_mini`.

### Dokumentation

| Dokument | Inhalt |
|----------|--------|
| [HARDWARE.md](docs/HARDWARE.md) | Schaltplan, Verkabelung, Stückliste |
| [SOFTWARE.md](docs/SOFTWARE.md) | Architektur, Protokoll, Module |
| [USAGE.md](docs/USAGE.md) | Bedienung, WebUI, Home Assistant |

---

## English

### Overview

This system enables **remote control and monitoring** of a Balboa hot tub via WiFi. An ESP8266 (Wemos D1 mini) reads the VL260 panel display signals and controls buttons via optocouplers.

**Features:**
- Real-time temperature display and control (26–40°C)
- Mode control (ECO / STANDARD / SLEEP)
- Light and jets control
- Heater status monitoring
- Web dashboard with live display
- **MQTT with Home Assistant Auto-Discovery** — automatic device detection
- MQTT broker configurable via WebUI (no hardcoding)
- WiFi configuration via captive portal (no source code changes needed)

### Quick Start

1. **Build hardware** → see [HARDWARE.md](docs/HARDWARE.md)
2. **Flash firmware:**
   ```bash
   cp src/config.h.example src/config.h
   pio run -e d1_mini -t upload
   ```
3. **Configure WiFi:** ESP creates a WiFi network "BalboaSpa-Setup" → connect → enter credentials
4. **Open web dashboard:** `http://<ESP-IP>/`
5. **Setup MQTT:** `http://<ESP-IP>/mqtt` → enter broker IP

### Updating Firmware over Wi-Fi

Install the OTA-enabled firmware **once over USB**. Then set `OTA_PASSWORD` privately in `src/config.h` and run:

```bash
./upload_ota.sh d1_mini 192.168.178.38
```

The script builds the firmware and uploads it over Wi-Fi with password authentication. For the isolated test device: `./upload_ota.sh test_d1_mini`.

### Documentation

| Document | Content |
|----------|---------|
| [HARDWARE.md](docs/HARDWARE.md) | Wiring diagram, connections, BOM |
| [SOFTWARE.md](docs/SOFTWARE.md) | Architecture, protocol, modules |
| [USAGE.md](docs/USAGE.md) | Operation, WebUI, Home Assistant |

---

## Project Structure / Projektstruktur

```
src/
├── main.cpp                       # Application entry point / Hauptprogramm
├── Balboa_VL260_Interface.h/.cpp  # Core display protocol driver / Display-Protokoll-Treiber
├── Balboa_MQTT.h/.cpp             # MQTT + HA Auto-Discovery
├── Balboa_WebDashboard.h/.cpp     # HTTP server + Web UI
├── Balboa_WiFiProvisioning.h/.cpp # WiFi captive portal
├── Balboa_TestMode.h/.cpp         # Serial test/debug interface
└── config.h.example               # Configuration template

docs/
├── HARDWARE.md                    # Hardware documentation
├── SOFTWARE.md                    # Software documentation
└── USAGE.md                       # Usage guide

extras/
├── docs/                          # Photos and reference images
└── measurements/                  # Oscilloscope captures

examples/                          # Example sketches
test/                              # Unit tests
archive/                           # Old/deprecated files
```

## Requirements / Voraussetzungen

### Hardware
- ESP8266 Wemos D1 mini
- Balboa GS100 controller with VL260 panel
- 2× ILQ74 Quad-Optokoppler DIP16 (alternativ / alternative: 8× PC817)
- 6× 220Ω Widerstand / resistor
- 2× 1kΩ Widerstand / resistor (Spannungsteiler / voltage divider)
- 2× 2kΩ Widerstand / resistor (Spannungsteiler / voltage divider)
- 4× 5kΩ Widerstand / resistor (Pull-Up)
- 2× RJ45-Buchse (eine zum Display, eine zur GS100-Platine / one to display, one to GS100 board)
- KiCad-Schaltplan / KiCad schematic: `archive/Balboa-GS100-ESP8266-Schaltplan/`

### Software
- [PlatformIO](https://platformio.org/) (VS Code Extension oder CLI)
- Libraries (werden automatisch installiert / auto-installed):
  - ArduinoJson ^6.21.0
  - PubSubClient ^2.8.0
  - WiFiManager ^0.16.0

## Home Assistant Entities

Nach MQTT-Verbindung erscheinen automatisch folgende Entitäten:
After MQTT connection, the following entities appear automatically:

| Entity | Type | DE | EN |
|--------|------|----|----|
| Whirlpool | Climate | Thermostat (26–40°C) | Thermostat (26–40°C) |
| Spa Licht | Switch | Licht ein/aus | Light on/off |
| Spa Jets | Switch | Pumpe ein/aus | Pump on/off |
| Spa Heizung | Binary Sensor | Heizungsstatus | Heater status |
| Spa Modus | Sensor | Aktueller Modus | Current mode |
| Spa Modus Auswahl | Select | Modus-Auswahl | Mode selection |
| Spa Display | Sensor | Display-Rohtext | Raw display text |
| Spa Wassertemperatur | Sensor | Wassertemperatur | Water temperature |

## Reference Implementations / Referenz-Implementierungen

- [Balboa GS510SZ](https://github.com/MagnusPer/Balboa-GS510SZ) — GS510SZ controller, button-press timing, MQTT
- [Balboa Worldwide App](https://github.com/ccutrer/balboa_worldwide_app) — Protocol reverse engineering, multi-brand support
- [kgstorm VL260](https://github.com/kgstorm/Balboa-GS100-with-VL260-topside) — ESP32/ESPHome, ISR optimization, HA integration

## License / Lizenz

[MIT License](LICENSE)

## Contributing / Mitwirken

See / Siehe [CONTRIBUTING.md](CONTRIBUTING.md)
