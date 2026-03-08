# Oszilloskop-Einstellungen für Hardware-Tests

## Allgemeine Einstellungen

**Spannungsbereich (Volt/Div):**
- **1 V/Div** oder **500 mV/Div** (zeigt 0V bis 3.3V optimal)
- GND-Level bei unterster Rasterlinie setzen
- AC/DC Kopplung: **DC** (um absolute Pegel zu sehen)

**Trigger:**
- **Edge Trigger** (Flanken-Trigger)
- **Steigende Flanke** (Rising Edge) ↗
- **Trigger-Level: 1.65V** (Mitte zwischen 0V und 3.3V)
- Trigger Mode: **AUTO** (zeigt auch bei fehlendem Signal etwas an)

**Erwartete Pegel:**
- **HIGH = 3.3V** (±0.2V Toleranz)
- **LOW = 0V** (max. 0.3V)

---

## Modi-spezifische Einstellungen

### Mode 1: PIN SWEEP (0-10s)
**Was passiert:** Jeder Pin einzeln für 1 Sekunde auf HIGH

**Zeitbasis:** `200 ms/Div` oder `500 ms/Div`
- 200ms/Div zeigt ~5 Pin-Wechsel auf dem Bildschirm
- 500ms/Div zeigt ~2 komplette Pin-Zyklen

**Was du sehen solltest:**
- Rechtecksignal: 1s HIGH (3.3V), dann kurz LOW, nächster Pin

**Messung:**
- HIGH-Zeit: **≈ 1000 ms**
- Saubere Flanken (Anstiegszeit < 1µs)

---

### Mode 2: FREQUENCY TEST (10-20s)
**Was passiert:** CLK-Pin (D5) mit 4 verschiedenen Frequenzen (je 2 Sekunden)

#### 1 Hz (erste 2 Sekunden)
**Zeitbasis:** `100 ms/Div`
- Zeigt 1-2 komplette Perioden
- Periode: **1000 ms** (500ms HIGH, 500ms LOW)

#### 10 Hz (nächste 2 Sekunden)
**Zeitbasis:** `20 ms/Div`
- Zeigt ~5 Perioden
- Periode: **100 ms** (50ms HIGH, 50ms LOW)

#### 100 Hz (nächste 2 Sekunden)
**Zeitbasis:** `2 ms/Div`
- Zeigt ~5 Perioden
- Periode: **10 ms** (5ms HIGH, 5ms LOW)

#### 1 kHz (letzte 2 Sekunden)
**Zeitbasis:** `200 µs/Div` oder `500 µs/Div`
- Zeigt mehrere Perioden
- Periode: **1 ms** (0.5ms HIGH, 0.5ms LOW)

**Was du sehen solltest:**
- Saubere Rechteckwellen mit 50% Duty Cycle
- Keine Überschwinger oder Ringing

---

### Mode 3: BUTTON SIMULATION (20-30s)
**Was passiert:** 120ms LOW-Pulse auf WARM, COOL, LIGHT, JETS (nacheinander)

**Zeitbasis:** `50 ms/Div` oder `20 ms/Div`
- 50ms/Div zeigt einen kompletten Puls
- 20ms/Div zeigt Puls-Details

**Trigger:** **Fallende Flanke** (Falling Edge) ↘

**Was du sehen solltest:**
- Signal normalerweise HIGH (3.3V)
- Kurzer **120ms LOW-Puls** (Pull-down aktiv)
- Pause zwischen Pulsen: ~2 Sekunden

**Messung:**
- Pulsbreite: **120 ms ± 5ms**
- LOW-Level während Puls: **0V**

---

### Mode 4: INPUT MONITOR (30-40s)
**Was passiert:** Nur Monitoring, keine Ausgabe

**Zeitbasis:** beliebig

**Hinweis:**
- Alle Output-Pins sollten LOW sein
- Wenn du ein Testsignal an DATA (D6) anlegst, wird es im Serial Monitor angezeigt

---

### Mode 5: ALL HIGH (40-50s)
**Was passiert:** Alle Pins auf 3.3V

**Zeitbasis:** egal (DC-Messung)

**Messung:**
- Multimeter oder DC-Messung am Oszi
- **WARM (D7): 3.3V**
- **COOL (D0): 3.3V**
- **LIGHT (D1): 3.3V**
- **JETS (D2): 3.3V**
- **CLK (D5): 3.3V**

**Was du prüfen solltest:**
- Alle Pins gleichzeitig auf 3.3V ± 0.1V
- Keine Spannungseinbrüche

---

### Mode 6: ALL LOW (50-60s)
**Was passiert:** Alle Pins auf 0V

**Zeitbasis:** egal (DC-Messung)

**Messung:**
- Multimeter oder DC-Messung am Oszi
- **Alle Pins: 0V** (max. 0.2V)

**Was du prüfen solltest:**
- Saubere 0V, kein Rauschen
- Keine "schwebenden" Pins

---

### Mode 7: BLINK TEST (60-70s)
**Was passiert:** Alle Pins synchron blinken (200ms ON, 200ms OFF)

**Zeitbasis:** `50 ms/Div`
- Zeigt 2-3 komplette Blink-Zyklen
- Periode: **400 ms** (200ms HIGH, 200ms LOW)

**Alternativ:** `100 ms/Div` (zeigt 1 kompletten Zyklus)

**Was du sehen solltest:**
- Alle Pins synchron (wenn mehrere Kanäle am Oszi)
- Saubere Rechteckwelle
- 50% Duty Cycle

**Messung:**
- HIGH-Zeit: **200 ms ± 10ms**
- LOW-Zeit: **200 ms ± 10ms**

---

## Schnellreferenz-Tabelle

| Modus | Zeit | Zeitbasis | Was messen |
|-------|------|-----------|------------|
| **1. PIN SWEEP** | 0-10s | 200 ms/Div | 1s Pulse pro Pin |
| **2a. FREQ 1Hz** | 10-12s | 100 ms/Div | 500ms HIGH/LOW |
| **2b. FREQ 10Hz** | 12-14s | 20 ms/Div | 50ms HIGH/LOW |
| **2c. FREQ 100Hz** | 14-16s | 2 ms/Div | 5ms HIGH/LOW |
| **2d. FREQ 1kHz** | 16-18s | 200 µs/Div | 0.5ms HIGH/LOW |
| **3. BUTTON SIM** | 20-30s | 50 ms/Div | 120ms LOW-Pulse |
| **4. INPUT MON** | 30-40s | - | Keine Ausgabe |
| **5. ALL HIGH** | 40-50s | DC | 3.3V konstant |
| **6. ALL LOW** | 50-60s | DC | 0V konstant |
| **7. BLINK** | 60-70s | 50 ms/Div | 200ms ON/OFF |

---

## Probes (Tastköpfe)

**Abschwächung:** 1:1 oder 10:1
- Bei **1:1**: Oszi zeigt direkt 3.3V an
- Bei **10:1**: Oszi zeigt 0.33V an → Faktor 10 im Kopf rechnen oder Oszi auf 10x stellen

**Tipp:** Für 3.3V Logik ist **1:1** oft besser (bessere Auflösung)

---

## Typische Probleme

### Kein Signal / flache Linie
- **GND-Clip nicht verbunden** → GND-Clip an ESP8266 GND
- **Falscher Trigger-Level** → AUTO-Modus oder Trigger auf 1.5V
- **Falscher Kanal** → Probe richtig angeschlossen?

### Signal verzerrt / verrauscht
- **GND-Schleife** → Probe-GND direkt am ESP8266 GND
- **Zu lange Probe-Leitung** → Kurze Verbindungen verwenden
- **Schlechte Massefläche** → Prüfe PCB-Layout

### Flanken zu langsam
- **Hohe Kapazität** → Kürzere Leitungen, weniger Last
- **Pull-up zu schwach** → Resistor-Wert prüfen (sollte 10kΩ sein)

### Pegel falsch (nicht 3.3V)
- **Spannungsversorgung prüfen** → ESP8266 VCC sollte 3.3V sein
- **Überlast** → Zu viel Strom gezogen?
- **Kurzschluss** → Verbindungen prüfen

---

## Kommandos während der Messung

Wenn du den Monitor laufen hast, kannst du parallel Serial-Kommandos senden:

```bash
# Bestimmten Modus direkt aktivieren
echo "3" > /dev/ttyUSB0     # Startet Mode 3 (Button Simulation)
echo "7" > /dev/ttyUSB0     # Startet Mode 7 (Blink)

# Info abrufen
echo "INFO" > /dev/ttyUSB0

# Status abrufen
echo "STATUS" > /dev/ttyUSB0
```

Oder mit Python:
```bash
# Mode 2 (Frequency Test) starten und dort bleiben
python3 -c "import serial; ser = serial.Serial('/dev/ttyUSB0', 115200); ser.write(b'2\n'); ser.close()"
```

---

## Pin-Belegung Referenz

| Pin | GPIO | Funktion | Farbe (falls markiert) |
|-----|------|----------|------------------------|
| D7 | GPIO13 | WARM Button | - |
| D0 | GPIO16 | COOL Button | - |
| D1 | GPIO5 | LIGHT Button | - |
| D2 | GPIO4 | JETS Button | - |
| D5 | GPIO14 | CLK Output | - |
| D6 | GPIO12 | DATA Input | - |
| D4 | GPIO2 | LED Status (built-in) | - |
| GND | - | Ground | Schwarz |
| 3V3 | - | Power | Rot |

**Wichtig:** Alle Signale sind 3.3V Logik! Nicht mit 5V messen/anlegen!
**Hinweis:** D8 (GPIO15) wird NICHT verwendet - hat Pull-Down, nur ~1V Output!
