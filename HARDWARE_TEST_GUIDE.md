# Hardware Test Guide - Balboa ESP8266

**Datum:** 8. Februar 2026  
**Zweck:** Verifikation der Hardware-Schaltung ohne Anschluss an Spa-Display  
**Benötigte Ausrüstung:** Oszilloskop oder Logic Analyzer, USB-Kabel, Serial Monitor

---

## 🎯 Übersicht

Dieses Test-Programm prüft alle GPIO-Pins und die Schaltung des ESP8266, **OHNE** dass das Spa-Display oder Control Board angeschlossen sein muss. Perfekt für:

- Erste Inbetriebnahme der Schaltung
- Verifikation der Pin-Verbindungen
- Spannungsmessungen (3.3V Logik)
- Test der Button-Schaltungen
- Signalintegritätsprüfung

---

## 📋 Vorbereitungen

### 1. Hardware-Test-Firmware flashen

```bash
cd /home/markus/maker-sachen/whirlpool/Balboa-GS100

# Backup der aktuellen Konfiguration (optional)
cp platformio.ini platformio.ini.backup

# Temporär nur hardware_test.cpp kompilieren
# Editiere platformio.ini und setze:
```

Füge in `platformio.ini` hinzu:

```ini
[env:hardware_test]
platform = espressif8266
board = d1_mini
framework = arduino
upload_speed = 921600
monitor_speed = 115200
build_flags = 
    -DHARDWARE_TEST_MODE
build_src_filter = 
    +<hardware_test.cpp>
    -<main.cpp>
    -<*.cpp>
```

Dann flashen:

```bash
pio run -e hardware_test -t upload
pio device monitor -b 115200
```

### 2. Oszilloskop / Logic Analyzer anschließen

**Wichtig:** ESP8266 arbeitet mit 3.3V Logik!

**Pin-Belegung (Wemos D1 mini):**

| Pin Label | GPIO | Funktion | Test-Typ |
|-----------|------|----------|----------|
| D5 | GPIO14 | CLK (Clock output) | OUTPUT - Frequenz-Tests |
| D6 | GPIO12 | DATA (Display input) | INPUT - Monitoring |
| D1 | GPIO5 | WARM Button | OUTPUT - Button-Simulation |
| D2 | GPIO4 | COOL Button | OUTPUT - Button-Simulation |
| D3 | GPIO0 | JETS Button | OUTPUT - Button-Simulation |
| D4 | GPIO2 | LIGHT Button | OUTPUT - Button-Simulation |
| GND | - | Masse | Referenz für Messungen |
| 3V3 | - | Versorgung | Spannungsmessung |

**Empfohlene Messungen:**

1. **GND** → Oszilloskop Masse (Kanal-Masse)
2. **D5 (CLK)** → Oszilloskop Kanal 1 (Haupttest-Pin)
3. **D1-D4** → Oszilloskop Kanal 2-4 oder Logic Analyzer
4. **3V3** → Multimeter (sollte exakt 3.3V anzeigen)

---

## 🔬 Test-Modi (automatischer Durchlauf)

Das Programm durchläuft **7 Test-Modi** automatisch, jeweils **10 Sekunden** pro Modus:

### Modus 1: PIN SWEEP
**Was passiert:**
- Jeder Output-Pin wird nacheinander für 1 Sekunde auf HIGH gesetzt
- Reihenfolge: D5 (CLK) → D1 (WARM) → D2 (COOL) → D4 (LIGHT) → D3 (JETS)

**Oszilloskop-Einstellungen:**
- Zeitbasis: 500ms/div
- Spannung: 1V/div
- Trigger: Steigende Flanke, 1.5V

**Was du sehen solltest:**
- Ein Pin nach dem anderen geht auf 3.3V
- Saubere Rechteck-Impulse
- Keine Überschwinger oder Ringing

**Serial Monitor zeigt:**
```
[PIN SWEEP] CLK(D5) -> HIGH
[PIN SWEEP] WARM(D1) -> HIGH
[PIN SWEEP] COOL(D2) -> HIGH
...
```

---

### Modus 2: FREQUENCY TEST
**Was passiert:**
- Pin D5 (CLK) generiert 4 verschiedene Frequenzen:
  - 1 Hz (500ms HIGH, 500ms LOW)
  - 10 Hz (50ms HIGH, 50ms LOW)
  - 100 Hz (5ms HIGH, 5ms LOW)
  - 1 kHz (0.5ms HIGH, 0.5ms LOW)

**Oszilloskop-Einstellungen:**
| Frequenz | Zeitbasis | Expected Period |
|----------|-----------|-----------------|
| 1 Hz | 200ms/div | 1000ms |
| 10 Hz | 20ms/div | 100ms |
| 100 Hz | 2ms/div | 10ms |
| 1 kHz | 200µs/div | 1ms |

**Was du sehen solltest:**
- Saubere Rechteckwellen
- 50% Duty Cycle (gleich lange HIGH/LOW Zeiten)
- Bei 1 kHz: Anstiegszeit < 100ns (ideal)

**Messung der Signalqualität:**
- Rise Time (tr): Sollte < 1µs sein
- Fall Time (tf): Sollte < 1µs sein
- Overshoot: Sollte < 10% sein
- Ringing: Sollte minimal sein

---

### Modus 3: BUTTON SIMULATION
**Was passiert:**
- Simuliert Button-Presses auf allen 4 Button-Pins
- Jeder Button wird für 120ms auf LOW gezogen (aktiv-low)
- Pause: 2 Sekunden zwischen Buttons

**Oszilloskop-Einstellungen:**
- Zeitbasis: 100ms/div
- Spannung: 1V/div
- Trigger: Fallende Flanke, 1.5V

**Was du sehen solltest:**
- Pin geht von 3.3V auf 0V (fallende Flanke)
- Bleibt 120ms auf 0V
- Geht zurück auf 3.3V (steigende Flanke)
- Saubere Flanken ohne Prellen

**Wichtig für deine Schaltung:**
- Wenn du Pull-up Widerstände hast: Pin sollte schnell auf 3.3V zurückkehren
- Wenn du Pull-down hast: Überprüfe Spannungslevel

---

### Modus 4: INPUT MONITOR
**Was passiert:**
- ESP überwacht Pin D6 (DATA) auf Signale
- Serial Monitor zeigt jeden Zustandswechsel an

**Test-Verfahren:**
1. Verbinde D6 mit GND → Serial sollte "LOW" melden
2. Verbinde D6 mit 3V3 → Serial sollte "HIGH" melden
3. Wiederhole mehrmals

**Serial Monitor zeigt:**
```
[INPUT] DATA(D6) = LOW (after 523ms, count: 1)
[INPUT] DATA(D6) = HIGH (after 1045ms, count: 2)
```

**Erwartetes Verhalten:**
- Schnelle Reaktion (< 10ms)
- Keine Fehlauslösungen (glitches)
- Stabiler Zustand bei floatendem Pin (wenn Pull-up/down vorhanden)

---

### Modus 5: ALL OUTPUTS HIGH
**Was passiert:**
- Alle Output-Pins dauerhaft auf 3.3V

**Oszilloskop-Einstellungen:**
- DC-Kopplung
- 1V/div
- Zeige mehrere Kanäle gleichzeitig

**Was du messen solltest:**
| Messung | Erwarteter Wert | Toleranz |
|---------|-----------------|----------|
| Spannung an Pin | 3.3V | ±5% (3.14V - 3.47V) |
| Spannung unter Last (LED) | ≥ 2.8V | - |
| Ripple / Noise | < 50mV pk-pk | - |

**Strommessung (optional):**
- Messe Strom an jedem Pin (mit Multimeter in Serie)
- Sollte < 12mA pro Pin sein (ESP8266 Limit: 12mA)

---

### Modus 6: ALL OUTPUTS LOW
**Was passiert:**
- Alle Output-Pins dauerhaft auf 0V

**Oszilloskop-Einstellungen:**
- DC-Kopplung, AC-gekoppelt für Noise-Messung
- 100mV/div

**Was du messen solltest:**
- Spannung sollte < 0.1V sein
- Masse-Potential stabil
- Kein Rauschen auf den Leitungen

---

### Modus 7: BLINK TEST
**Was passiert:**
- Alle Pins blinken synchron
- 200ms HIGH, 200ms LOW

**Oszilloskop-Einstellungen:**
- Zeitbasis: 100ms/div
- Multi-Kanal-Anzeige

**Was du sehen solltest:**
- Alle Kanäle perfekt synchron
- Keine Phasenverschiebung zwischen Pins
- Gleichmäßige Timing

**Logic Analyzer:**
- Perfekt für diesen Test!
- Zeigt alle 5 Pins gleichzeitig
- Timing-Analyse: Alle Flanken bei exakt gleichem Zeitpunkt

---

## 🖥️ Serial Monitor Kommandos

Während der Test läuft, kannst du diese Kommandos eingeben:

```
HELP      - Zeigt alle Kommandos
STATUS    - Zeigt aktuellen Modus und Pin-Zustände
INFO      - Zeigt System-Informationen (Chip ID, RAM, etc.)
1-7       - Springe direkt zu Test-Modus 1-7
NEXT      - Springe zum nächsten Modus
RESTART   - Starte Test-Sequenz von vorne
```

**Beispiel:**
```
>>> STATUS

=== CURRENT STATUS ===
Mode: 2
Uptime: 45 seconds

Pin States:
  CLK(D5): HIGH
  WARM(D1): LOW
  COOL(D2): LOW
  LIGHT(D4): LOW
  JETS(D3): LOW
  DATA(D6): LOW
```

---

## 📊 Logic Analyzer Setup

**Empfohlene Software:** PulseView / Sigrok

**Kanal-Belegung:**
```
CH0: D5 (CLK)     - Grün
CH1: D1 (WARM)    - Blau
CH2: D2 (COOL)    - Gelb
CH3: D4 (LIGHT)   - Rot
CH4: D3 (JETS)    - Magenta
CH5: D6 (DATA)    - Cyan
GND: ESP GND      - Schwarz
```

**Sample-Rate:**
- Minimum: 1 MSa/s (für Modus 1-3)
- Empfohlen: 10 MSa/s (für Frequenz-Test)
- Maximum: 24 MSa/s (für Detailanalyse)

**Trigger:**
- Trigger auf CLK (D5), steigende Flanke
- Pre-Trigger: 10%
- Capture: 100k Samples

**Decoder hinzufügen (für spätere Tests):**
- SPI Decoder (wenn Display angeschlossen)
- UART Decoder (für Serial Debug)

---

## ✅ Test-Checkliste

### Basis-Tests (ohne Oszilloskop)
- [ ] Serial Monitor zeigt System-Start
- [ ] Built-in LED blinkt (1 Hz)
- [ ] Alle Modi durchlaufen automatisch
- [ ] Kommandos (HELP, STATUS, INFO) funktionieren
- [ ] Keine Error-Meldungen im Serial Monitor

### Oszilloskop-Tests
- [ ] **Modus 1 (Pin Sweep):** Alle Pins einzeln auf 3.3V
- [ ] **Modus 2 (Frequency):** Alle 4 Frequenzen sichtbar und korrekt
- [ ] **Modus 3 (Button):** 120ms LOW-Impulse, saubere Flanken
- [ ] **Modus 4 (Input):** D6 reagiert auf GND/3V3 Verbindung
- [ ] **Modus 5 (All High):** Alle Pins stabil auf 3.3V
- [ ] **Modus 6 (All Low):** Alle Pins stabil auf 0V
- [ ] **Modus 7 (Blink):** Synchrones Blinken aller Pins

### Spannungsmessungen
- [ ] 3V3 Pin: 3.3V ±5%
- [ ] 5V Pin (USB): 5V ±5%
- [ ] GND: 0V (Referenz)
- [ ] Output HIGH: 3.1V - 3.3V
- [ ] Output LOW: 0V - 0.2V

### Signalqualität (fortgeschritten)
- [ ] Rise Time: < 1µs
- [ ] Fall Time: < 1µs
- [ ] Overshoot: < 10%
- [ ] Undershoot: < 10%
- [ ] Ringing: < 3 Zyklen
- [ ] Duty Cycle (Freq Test): 50% ±5%

### Schaltungs-Spezifisch
- [ ] Pull-up/Pull-down Widerstände überprüft
- [ ] Button-Pins: Open-Collector oder Push-Pull?
- [ ] Strombegrenzung bei LED-Ausgängen (falls vorhanden)
- [ ] EMV-Filter (Kondensatoren) korrekt platziert

---

## 🔧 Troubleshooting

### Problem: Kein Serial Output
**Lösung:**
- USB-Kabel überprüfen (Datenleitungen!)
- Richtiger COM-Port: `/dev/ttyUSB0`
- Baudrate: 115200
- ESP Reset-Button drücken

### Problem: Pin bleibt auf LOW
**Mögliche Ursachen:**
- Pin kurzgeschlossen mit GND
- Beschädigter GPIO
- Falscher Pin in Schaltung

**Test:**
- Trenne Pin von Schaltung
- Messe Widerstand Pin → GND (sollte > 1kΩ sein)
- Teste mit anderem Pin

### Problem: Pin zeigt nur 1.5V statt 3.3V
**Mögliche Ursachen:**
- Zu hohe Last (> 12mA)
- Pull-down Widerstand zu niedrig
- Kurzschluss zu 1.8V Rail

**Test:**
- Messe Strom (sollte < 12mA sein)
- Trenne Last, messe erneut
- Überprüfe Widerstandswerte

### Problem: Rauschen / Glitches auf Signal
**Mögliche Ursachen:**
- Fehlende Masse-Verbindung
- Zu lange Leitungen (Kapazität)
- EMV-Störungen von Netzteil

**Lösungen:**
- Kurze, verdrillte Leitungen verwenden
- 100nF Kondensator nahe ESP (3V3 → GND)
- Oskilloskop Masse richtig anschließen

### Problem: ESP bootet nicht / crasht
**Symptome im Serial:**
```
ets Jan  8 2013,rst cause:2, boot mode:(3,6)
```

**Lösung:**
- D3 (GPIO0) darf beim Boot nicht LOW sein
- D4 (GPIO2) muss beim Boot HIGH sein
- Trenne externe Schaltung, teste erneut

---

## 📸 Erwartete Oszilloskop-Bilder

### Modus 2 - 1 kHz Rechteck-Signal
```
3.3V  ┌─┐ ┌─┐ ┌─┐ ┌─┐
      │ │ │ │ │ │ │ │
      │ │ │ │ │ │ │ │
0V    ┘ └─┘ └─┘ └─┘ └─
      |--1ms--|
      
Rise time: ~100ns
Fall time: ~100ns
Duty: 50%
```

### Modus 3 - Button Press (120ms)
```
3.3V  ────┐         ┌────
          │         │
          │ 120ms   │
0V        └─────────┘
          |_________|
          
Fall: ~50ns
Rise: ~100ns (je nach Pull-up)
```

### Modus 7 - Blink Test (alle Pins)
```
CH0 (CLK)   ┌──┐  ┌──┐  ┌──┐
CH1 (WARM)  ┌──┐  ┌──┐  ┌──┐
CH2 (COOL)  ┌──┐  ┌──┐  ┌──┐
CH3 (LIGHT) ┌──┐  ┌──┐  ┌──┐
CH4 (JETS)  ┌──┐  ┌──┐  ┌──┐
            |200ms|
            
Alle Flanken synchron!
```

---

## ⚡ Nächste Schritte

Nach erfolgreichem Hardware-Test:

1. **Flash normale Firmware zurück:**
   ```bash
   pio run -t upload
   ```

2. **Display anschließen:**
   - CLK (D5) → Display Clock
   - DATA (D6) → Display Data
   - GND → Display GND

3. **Erste Display-Tests:**
   - FRAME:0x2F3704 (79°C, Light ON)
   - SCENARIO:1 (Boot-Sequenz)

4. **Button-Schaltung testen:**
   - Mit echten Tasten am Spa
   - Oszilloskop auf Button-Pins

---

## 📚 Referenz: ESP8266 Specs

**GPIO Limits:**
- Output HIGH: 3.3V @ 12mA max
- Output LOW: < 0.4V @ 12mA max
- Input HIGH: > 2.0V
- Input LOW: < 0.8V
- Absolute max Rating: -0.3V bis +3.6V

**DO NOT:**
- ❌ 5V an GPIO anlegen (zerstört Chip!)
- ❌ Mehr als 12mA pro Pin ziehen
- ❌ GPIO0, GPIO2 beim Boot falsch beschalten

**Boot-Mode Pins:**
- GPIO0 (D3): HIGH für normalen Boot
- GPIO2 (D4): HIGH für normalen Boot  
- GPIO15: LOW für normalen Boot (nicht verfügbar auf D1 mini)

---

**Viel Erfolg beim Testen! 🎉**

Bei Fragen: Siehe Serial Monitor Output oder kontaktiere mich.
