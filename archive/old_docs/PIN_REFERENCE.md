# Pin-Belegung - Balboa GS100 ESP8266 Interface

## Aktuelle Pin-Konfiguration (Final)

### Spa-Interface Pins
| Funktion | ESP Pin | GPIO | Richtung | Beschreibung |
|----------|---------|------|----------|--------------|
| **CLK**  | D5 | GPIO14 | Input  | Clock-Signal vom Display (ISR) |
| **DATA** | D6 | GPIO12 | Input  | Daten vom Display lesen |
| **Status LED** | D4 | GPIO2 | Output |Blaue LED (invertiert) |

### Button-Simulation Pins (120ms HIGH-Puls via Optokoppler)
| Button | ESP Pin | GPIO | Beschreibung |
|--------|---------|------|--------------|
| **WARM**  | D7 | GPIO13 | Temperatur erhöhen |
| **COOL**  | D0 | GPIO16 | Temperatur senken |
| **LIGHT** | D1 | GPIO5  | Beleuchtung umschalten |
| **JETS**  | D2 | GPIO4  | Pumpe umschalten |
|----------|---------|------|--------------|


## Status LED-Verhalten (ESP Board)

### Heartbeat (System läuft)
- **Intervall:** Alle 3 Sekunden
- **Dauer:** 100ms Blink
- **Bedeutung:** System arbeitet normal

### Button-Feedback
- **Trigger:** Button-Klick im WebDashboard
- **Dauer:** 300ms Blink
- **Bedeutung:** Befehl wurde empfangen und GPIO-Puls gesendet

## Signale (für Oszilloskop-Messungen)

### Button-Pulse
- **Ruhezustand:** LOW (0V) – Optokoppler aus → PCB sieht GND (Taste nicht gedrückt)
- **Aktiv:** HIGH (3.3V) für 120ms – Optokoppler an → PCB sieht 5V (Taste gedrückt)
- **Trigger:** Steigende Flanke
- **Oszilloskop:** 50 ms/Div, 1V/Div

### Beispiel - WARM Button Test:
1. Oszilloskop an **D7** (GPIO13)
2. Trigger: Fallende Flanke bei 1.5V
3. Browser: http://192.168.178.195
4. Klick auf 🔥 WARM
5. Erwartung: 120ms HIGH-Puls + LED blinkt 300ms

## Stromversorgung

### Während Entwicklung (USB)
- **5V vom Controller Board:** Abklemmen/Trennen
- **USB:** Versorgt ESP8266 + Schaltung
- **Serial Monitor:** Verfügbar

### Im Betrieb (Spa)
- **5V vom Controller Board:** An ESP VIN/5V
- **USB:** Abziehen
- **Serial Monitor:** Nicht verfügbar (optional: FTDI-Adapter)

## Pin-Übersicht Wemos D1 mini

```
         ESP8266 Wemos D1 mini
              [ Antenne ]

    RST  o                    o TX  (GPIO1)
    A0   o                    o RX  (GPIO3)
    D0   o  (GPIO16) → COOL  o D1  (GPIO5)  → LIGHT
    D5   o  (GPIO14) → CLK   o D2  (GPIO4)  → JETS
    D6   o  (GPIO12) → DATA  o D3  (GPIO0)
    D7   o  (GPIO13) → WARM  o D4  (GPIO2)  LED
    D8   o  (GPIO15) [!PD]   o GND
    3V3  o                    o 5V
   [RST]                          ← Reset-Taste
                 [USB]
```
`[!PD]` = 10k Pull-down – NICHT für Button-Ausgabe verwenden!

## WebDashboard

**URL:** http://192.168.178.195

**Buttons verfügbar:**
- 🔥 **WARM** - Erhöht Zieltemperatur (Puls auf D7)
- ❄️ **COOL** - Senkt Zieltemperatur (Puls auf D0)
- 💡 **LIGHT** - Schaltet Beleuchtung (Puls auf D1)
- 🌀 **JETS** - Schaltet Pumpe/Jets (Puls auf D2)

**Live-Updates:**
- Status wird alle 2 Sekunden aktualisiert
- Zeigt: Temperatur, Ziel, Heizung, Jets, Licht, Modus

## Nächste Schritte

### 1. Hardware-Verdrahtung
- Verbinde Buttons laut Tabelle oben
- CLK, DATA an Spa-Display anschließen
- GND gemeinsam verbinden
- 5V vom Spa-Controller → ESP (USB entfernen!)

### 2. Test mit Spa-Display
- Display und Controller Board anschließen
- ESP empfängt Frames vom Display
- Buttons senden Befehle an Spa
- WebDashboard zeigt Live-Status

### 3. Fehlersuche
- Serial Monitor: `make monitor` oder `pio device monitor`
- LED blinkt = System läuft
- Oszilloskop an Button-Pins = Pulse sichtbar
- Browser Konsole F12 = WebDashboard Debug

## Wichtige Befehle

```bash
# Build + Upload
make upload
# oder
pio run -e d1_mini -t upload

# Serial Monitor
make monitor
# oder  
pio device monitor -p /dev/ttyUSB0 -b 115200

# Hardware Test (ohne Spa)
pio run -e hardware_test -t upload

# Status check
curl http://192.168.178.195/api/status
```

## Notizen

- **LED invertiert:** LOW = an, HIGH = aus
- **Buttons aktiv-HIGH:** Ruhezustand OUTPUT LOW, beim Drücken 120ms HIGH (via Optokoppler)
- **D0 (GPIO16):** Für digitale Ausgänge geeignet (COOL Button)
- **D8 (GPIO15):** NICHT VERWENDEN - Pull-Down-Widerstand, nur ~1V Ausgangsspannung!
- **WiFi:** Automatische Verbindung zu "Julias WLAN-Netzwerk"
