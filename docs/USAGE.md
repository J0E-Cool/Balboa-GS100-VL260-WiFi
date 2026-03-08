# Bedienungsanleitung / User Guide

[English](#english) | [Deutsch](#deutsch)

---

## Deutsch

### Ersteinrichtung

#### Schritt 1: Firmware flashen

1. Repository klonen:
   ```bash
   git clone <repository-url>
   cd Balboa-GS100
   ```

2. Konfigurationsdatei anlegen:
   ```bash
   cp src/config.h.example src/config.h
   ```
   > Die Datei `config.h` enthält nur Pin-Definitionen und wird nicht für WiFi/MQTT benötigt.

3. Firmware kompilieren und flashen (ESP muss per USB verbunden sein):
   ```bash
   pio run -e d1_mini -t upload
   ```
   Alternativ in VS Code: **PlatformIO: Upload** im linken Menü.

#### Schritt 2: WiFi einrichten

1. Nach dem ersten Start erstellt der ESP ein WLAN-Netzwerk: **"BalboaSpa-Setup"**
2. Mit diesem Netzwerk verbinden (kein Passwort nötig)
3. Ein Browser öffnet sich automatisch oder `http://192.168.4.1/` manuell aufrufen
4. Auf **"Configure WiFi"** klicken
5. Heimnetzwerk (SSID) und Passwort eingeben → **Save**
6. Der ESP verbindet sich automatisch und startet das Dashboard
7. Die IP-Adresse erscheint im Serial Monitor (115200 Baud)

#### Schritt 3: Hardware anschließen

1. ESP8266 per RJ45 mit dem VL260-Bedienfeld verbinden (siehe [HARDWARE.md](HARDWARE.md))
2. ESP kann über USB oder über die 5V-Leitung des RJ45 mit Strom versorgt werden

#### Schritt 4: Dashboard öffnen

Im Browser die IP-Adresse des ESP eingeben: `http://192.168.x.x/`

---

### Web-Dashboard

<img src="../extras/docs/BalboaSpaControlWebUI.png" width="300" align="right">

#### Anzeige-Boxen

| Box | Farbe | Bedeutung |
|-----|-------|-----------|
| Temperatur | Blau | Echtzeit-Temperatur vom Whirlpool |
| Temperatur | Orange (~) | Letzte bekannte Temperatur (>15s nicht aktualisiert) |
| Temperatur | Grau (--) | Noch keine Temperatur empfangen |
| Zieltemperatur | Immer | Manuell eingestellte Solltemperatur |
| Display | Text | Rohtext vom VL260-Display |

#### Tasten

| Taste | Funktion |
|-------|----------|
| ▲ WARM | Zieltemperatur +1°C und WARM-Taste am Whirlpool drücken |
| ▼ COOL | Zieltemperatur -1°C und COOL-Taste am Whirlpool drücken |
| LICHT | Licht ein/aus schalten |
| JETS | Jets (Pumpe) ein/aus schalten |
| ECO | Modus auf ECO setzen |
| STANDARD | Modus auf STANDARD setzen |
| SLEEP | Modus auf SLEEP setzen |

> **Hinweis:** Wenn die Zieltemperatur verändert wird, blinkt das Whirlpool-Display kurz (Set-Mode). Das ist normal und zeigt an, dass die Taste erfolgreich gedrückt wurde.

#### Modi erkennen

Der aktuell aktive Modus wird automatisch erkannt:
- **ECO:** Display zeigt kurz "Ec"
- **SLEEP:** Display zeigt kurz "SL"
- **STANDARD:** Wird erkannt, wenn 30 Sekunden lang kein Modus-Text angezeigt wird

---

### MQTT und Home Assistant

#### MQTT-Broker einrichten

Als Broker empfehlen wir die **Mosquitto** Add-on für Home Assistant:

1. In Home Assistant: **Einstellungen → Add-ons → Add-on Store**
2. "Mosquitto broker" suchen und installieren
3. Mosquitto starten und die IP-Adresse von Home Assistant notieren

#### ESP mit MQTT verbinden

1. Dashboard öffnen: `http://<ESP-IP>/`
2. Unten auf **"MQTT-Einstellungen"** klicken (oder direkt `http://<ESP-IP>/mqtt`)
3. Formular ausfüllen:
   - **Broker:** IP-Adresse von Home Assistant (z.B. `192.168.1.10`)
   - **Port:** `1883` (Standard)
   - **Benutzer:** MQTT-Benutzername (optional)
   - **Passwort:** MQTT-Passwort (optional)
4. **Speichern** klicken
5. Status zeigt "Verbunden" wenn erfolgreich

> Die Konfiguration wird im Flash-Speicher des ESP gespeichert und bleibt nach Neustarts erhalten.

#### Home Assistant

Sobald der ESP mit dem MQTT-Broker verbunden ist, erkennt Home Assistant automatisch alle **8 Entitäten** über Auto-Discovery:

| Entität | Typ | Funktion |
|---------|-----|----------|
| Whirlpool | Klimagerät | Thermostat (26–40°C) |
| Spa Licht | Schalter | Licht ein/aus |
| Spa Jets | Schalter | Jets ein/aus |
| Spa Heizung | Binärsensor | Heizungsstatus |
| Spa Modus | Sensor | Aktueller Modus |
| Spa Modus Auswahl | Auswahl | Modus setzen (ECO/STANDARD/SLEEP) |
| Spa Display | Sensor | Display-Rohtext |
| Spa Wassertemperatur | Sensor | Wassertemperatur in °C |

Die Entitäten erscheinen unter **Einstellungen → Geräte & Dienste → MQTT**.

#### Automatisierungen in Home Assistant

Beispiel: Whirlpool auf 37°C heizen wenn ich nach Hause komme:

```yaml
automation:
  - alias: "Whirlpool aufheizen"
    trigger:
      - platform: state
        entity_id: person.ich
        to: home
    action:
      - service: climate.set_temperature
        target:
          entity_id: climate.whirlpool
        data:
          temperature: 37
```

---

### Fehlerbehebung

#### Dashboard nicht erreichbar

1. IP-Adresse prüfen (Serial Monitor bei 115200 Baud öffnen)
2. Im selben WLAN wie der ESP befinden
3. ESP neu starten und IP erneut prüfen

#### WLAN-Zugangsdaten vergessen

Serielle Verbindung bei 115200 Baud öffnen und eingeben:
```
RESET_WIFI
```
Der ESP löscht die gespeicherten Zugangsdaten und öffnet wieder den Captive Portal.

Alternativ per Python-Skript:
```bash
python3 tools/serial_monitor.py
```

#### Temperatur zeigt "--" oder orange "\~XX°C"

- **"--" (grau):** Noch keine Verbindung mit dem Whirlpool. Hardware-Anschluss prüfen.
- **"\~XX°C" (orange):** Verbindung zum Whirlpool funktionierte, aber letzte Daten sind >15 Sekunden alt. Kabel-Verbindung prüfen.
- **Normal beim Start:** Erst nach 10 stabilen Frames wird die Temperatur als gültig angezeigt

#### MQTT nicht verbunden

1. Brokeronfiguration prüfen: `http://<ESP-IP>/mqtt`
2. IP-Adresse des Brokers prüfen (nicht Hostname raten, IP eingeben)
3. Mosquitto läuft? In HA: Add-ons → Mosquitto → Status
4. ESP und HA im selben Netzwerk?

#### Modus bleibt "UNBEKANNT"

Normal beim Start — der Modus wird passiv erkannt:
- ECO/SLEEP: Erscheinen sofort wenn das Display den Modus kurz anzeigt
- STANDARD: Erst nach 30 Sekunden normaler Anzeige (nur Temperatur)
- **Nicht** den `queryCurrentMode()`-Aufruf zum Boot hinzufügen — das war schädlich!

#### Temperatursollwert wird nicht angenommen

Der Sollwert wird über simulierte Tastendrücke gesetzt:
- Differenz von N Grad = N × WARM oder COOL Tastendrücke mit 300ms Pause
- Bei großen Unterschieden kann das mehrere Sekunden dauern
- Das Display blinkt während des Set-Modes — das ist Normal

---

### Entwicklung / Debugging

#### Serielle Befehle

Serial Monitor bei 115200 Baud öffnen (z.B. `python3 tools/serial_monitor.py`):

```
HELP              - Alle Befehle anzeigen
STATUS            - Aktuellen Status anzeigen
FRAME:0xHHHHHH   - Einzelnen Frame injizieren (für Tests)
SCENARIO:N        - Vordefiniertes Szenario abspielen (1-6)
```

#### PlatformIO Tests

Unit-Tests ohne Hardware auf Linux ausführen:

```bash
pio test -e native
```

---

## English

### Initial Setup

#### Step 1: Flash Firmware

1. Clone repository:
   ```bash
   git clone <repository-url>
   cd Balboa-GS100
   ```

2. Create configuration file:
   ```bash
   cp src/config.h.example src/config.h
   ```
   > The `config.h` file only contains pin definitions; it is not needed for WiFi/MQTT.

3. Compile and flash firmware (ESP must be connected via USB):
   ```bash
   pio run -e d1_mini -t upload
   ```
   Alternatively in VS Code: **PlatformIO: Upload** in the left menu.

#### Step 2: Configure WiFi

1. After first boot, the ESP creates a WiFi network: **"BalboaSpa-Setup"**
2. Connect to this network (no password required)
3. A browser opens automatically, or manually navigate to `http://192.168.4.1/`
4. Click **"Configure WiFi"**
5. Enter home network SSID and password → **Save**
6. The ESP connects automatically and starts the dashboard
7. The IP address appears in the Serial Monitor (115200 baud)

#### Step 3: Connect Hardware

1. Connect the ESP8266 to the VL260 panel via RJ45 (see [HARDWARE.md](HARDWARE.md))
2. ESP can be powered via USB or via the 5V line on the RJ45 cable

#### Step 4: Open Dashboard

Enter the ESP's IP address in a browser: `http://192.168.x.x/`

---

### Web Dashboard

<img src="../extras/docs/BalboaSpaControlWebUI.png" width="300" align="right">

#### Display Boxes

| Box | Color | Meaning |
|-----|-------|---------|
| Temperature | Blue | Real-time temperature from spa |
| Temperature | Orange (~) | Last known temperature (not updated for >15s) |
| Temperature | Gray (--) | No temperature received yet |
| Target Temp | Always | Manually set target temperature |
| Display | Text | Raw text from VL260 display |

#### Buttons

| Button | Function |
|--------|----------|
| ▲ WARM | Target temperature +1°C and press WARM button on spa |
| ▼ COOL | Target temperature -1°C and press COOL button on spa |
| LIGHT | Toggle light on/off |
| JETS | Toggle jets (pump) on/off |
| ECO | Set mode to ECO |
| STANDARD | Set mode to STANDARD |
| SLEEP | Set mode to SLEEP |

> **Note:** When changing the target temperature, the spa display briefly blinks (set-mode). This is normal and indicates the button press was successful.

#### Mode Detection

The currently active mode is automatically detected:
- **ECO:** Display briefly shows "Ec"
- **SLEEP:** Display briefly shows "SL"
- **STANDARD:** Detected when no mode text appears for 30 seconds

---

### MQTT and Home Assistant

#### Set Up MQTT Broker

We recommend the **Mosquitto** add-on for Home Assistant:

1. In Home Assistant: **Settings → Add-ons → Add-on Store**
2. Search for "Mosquitto broker" and install it
3. Start Mosquitto and note the IP address of Home Assistant

#### Connect ESP to MQTT

1. Open dashboard: `http://<ESP-IP>/`
2. Click **"MQTT Settings"** at the bottom (or directly `http://<ESP-IP>/mqtt`)
3. Fill in the form:
   - **Broker:** IP address of Home Assistant (e.g., `192.168.1.10`)
   - **Port:** `1883` (default)
   - **User:** MQTT username (optional)
   - **Password:** MQTT password (optional)
4. Click **Save**
5. Status shows "Connected" if successful

> The configuration is stored in the ESP's flash memory and persists across reboots.

#### Home Assistant

Once the ESP is connected to the MQTT broker, Home Assistant automatically discovers all **8 entities** via Auto-Discovery:

| Entity | Type | Function |
|--------|------|----------|
| Whirlpool | Climate | Thermostat (26–40°C) |
| Spa Light | Switch | Light on/off |
| Spa Jets | Switch | Jets on/off |
| Spa Heater | Binary Sensor | Heater status |
| Spa Mode | Sensor | Current mode |
| Spa Mode Select | Select | Set mode (ECO/STANDARD/SLEEP) |
| Spa Display | Sensor | Raw display text |
| Spa Water Temp | Sensor | Water temperature in °C |

Entities appear under **Settings → Devices & Services → MQTT**.

#### Home Assistant Automations

Example: Heat spa to 37°C when coming home:

```yaml
automation:
  - alias: "Preheat spa"
    trigger:
      - platform: state
        entity_id: person.me
        to: home
    action:
      - service: climate.set_temperature
        target:
          entity_id: climate.whirlpool
        data:
          temperature: 37
```

---

### Troubleshooting

#### Dashboard Not Reachable

1. Check IP address (open Serial Monitor at 115200 baud)
2. Be on the same WiFi network as the ESP
3. Restart ESP and check IP again

#### Forgotten WiFi Credentials

Open serial connection at 115200 baud and type:
```
RESET_WIFI
```
The ESP deletes stored credentials and opens the captive portal again.

Alternatively using the Python script:
```bash
python3 tools/serial_monitor.py
```

#### Temperature Shows "--" or Orange "\~XX°C"

- **"--" (gray):** No connection to the spa yet. Check hardware connections.
- **"\~XX°C" (orange):** Spa connection worked previously but last data is >15 seconds old. Check cable connection.
- **Normal at startup:** Temperature is only shown as valid after 10 stable frames.

#### MQTT Not Connected

1. Check broker configuration: `http://<ESP-IP>/mqtt`
2. Check broker IP address (don't guess hostname, enter IP)
3. Is Mosquitto running? In HA: Add-ons → Mosquitto → Status
4. Is ESP on the same network as HA?

#### Mode Stays "UNKNOWN"

Normal at startup — mode is detected passively:
- ECO/SLEEP: Appear immediately when display briefly shows mode text
- STANDARD: Only after 30 seconds of normal display (temperature only)
- Do **not** add `queryCurrentMode()` call at boot — it was harmful!

#### Target Temperature Not Accepted

The target temperature is set via simulated button presses:
- Difference of N degrees = N × WARM or COOL presses with 300ms delay
- Large differences may take several seconds
- The display blinks during set-mode — this is normal

---

### Development / Debugging

#### Serial Commands

Open Serial Monitor at 115200 baud (e.g., `python3 tools/serial_monitor.py`):

```
HELP              - Show all commands
STATUS            - Show current status
FRAME:0xHHHHHH   - Inject single frame (for testing)
SCENARIO:N        - Run predefined scenario (1-6)
```

#### PlatformIO Tests

Run unit tests without hardware on Linux:

```bash
pio test -e native
```
