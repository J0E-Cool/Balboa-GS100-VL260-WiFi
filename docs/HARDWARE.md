# Hardware / Hardware-Aufbau

[English](#english) | [Deutsch](#deutsch)

> **KiCad-Schaltplan / KiCad schematic:** `archive/Balboa-GS100-ESP8266-Schaltplan/`

---

## Deutsch

### Topologie

Der ESP8266 wird **inline** zwischen VL260-Display und GS100-Kontrollplatine eingeschleift — beide Seiten haben je eine RJ45-Buchse:

```
VL260 Display ── J1-Display (RJ45) ── [ESP8266 + ILQ74] ── J2-ControlBoard (RJ45) ── GS100 Platine
```

- **Datenanzeige (passiv):** Clock + Data werden vom Bus abgehört (über Spannungsteiler auf 3,3V)
- **Tasten (aktiv):** ESP steuert die Optokoppler, die den Tastendrücken entsprechen

### Stückliste / BOM

| Bauteil | Anzahl | Beschreibung |
|---------|--------|--------------|
| Wemos D1 mini | 1 | ESP8266 Entwicklungsboard |
| ILQ74 Quad-Optokoppler DIP16 | 2 | Je 4 Kanäle galvanische Trennung (Vishay / ähnlich) |
| Widerstand 220Ω | 6 | Strom-Begrenzer LED-Seite + GPIO-Schutz |
| Widerstand 1kΩ | 2 | Spannungsteiler CLK/DATA Serie |
| Widerstand 2kΩ | 2 | Spannungsteiler CLK/DATA Pull-Down |
| Widerstand 5kΩ | 4 | Pull-Up Optokoppler-Ausgangsseite (5V) |
| RJ45-Buchse | 2 | J1 → Display, J2 → GS100-Platine |
| Micro-USB Kabel | 1 | Stromversorgung ESP8266 |

> Alternativ zu 2× ILQ74: 8× PC817 Einzeloptokoppler (zuzüglich DIP-Sockel entfällt)

### Pin-Belegung ESP8266

```
Wemos D1 Mini:

  D5 (GPIO14) ── Clock Input    (via Spannungsteiler + 220Ω)
  D6 (GPIO12) ── Data Input     (via Spannungsteiler + 220Ω)
  D7 (GPIO13) ── Warm Button    (via ILQ74 U5, 220Ω)
  D0 (GPIO16) ── Cool Button    (via ILQ74 U6, 220Ω)  ← D8 hat internen Pull-Down!
  D1 (GPIO5)  ── Light Button   (via ILQ74 U5, 220Ω)
  D2 (GPIO4)  ── Jets Button    (via ILQ74 U6, 220Ω)
  5V          ── 5V Bus         (von J1 Pin 1)
  GND         ── Masse          (von J1/J2 Pin 4)
```

### RJ45-Steckerbelegung

<img src="../extras/docs/RJ45-jack.png" width="300">

| RJ45 Pin | Funktion | J1 (Display) | J2 (ControlBoard) |
|----------|----------|-------------|-------------------|
| 1 | 5V DC | Eingang | Eingang |
| 2 | Button Warm | ▶ Optokoppler U5 ch1 Kollektor | Optokoppler U5 ch1 Kollektor |
| 3 | Button Light | ▶ Optokoppler U5 ch2 Kollektor | Optokoppler U5 ch2 Kollektor |
| 4 | GND | Masse | Masse |
| 5 | Display Data | ▶ Spannungsteiler → D6 | durchgeschleift |
| 6 | Display Clock | ▶ Spannungsteiler → D5 | durchgeschleift |
| 7 | Button Jets | ▶ Optokoppler U6 ch1 Kollektor | Optokoppler U6 ch1 Kollektor |
| 8 | Button Cool | ▶ Optokoppler U6 ch2 Kollektor | Optokoppler U6 ch2 Kollektor |

### Schaltplan

```
GS100 (J2)          ESP8266 Wemos D1 mini          VL260 Display (J1)
==========          =====================          =================

Pin 4 (GND) ─────────────── GND ─────────────────── Pin 4 (GND)
Pin 1 (5V)  ─────────────── 5V  ─────────────────── Pin 1 (5V)

                ┌─ R16 (1kΩ) ─┬─ R2 (220Ω) ─── D5 (GPIO14)
Pin 6 (CLK) ───┤              └─ R17 (2kΩ) ─── GND
                └──────────────────────────────── Pin 6 (CLK)

                ┌─ R18 (1kΩ) ─┬─ R3 (220Ω) ─── D6 (GPIO12)
Pin 5 (DATA) ──┤              └─ R19 (2kΩ) ─── GND
                └──────────────────────────────── Pin 5 (DATA)

                     ILQ74 (U5)
Pin 2 (WARM) ── Kollektor ─── Emitter → GND
                5kΩ ─── 5V ─── Kollektor
                5kΩ ─── 5V ─── Kollektor       Pin 2 (WARM) ◄─ Kollektor
                Anode ─── R12 (220Ω) ─── D7 (GPIO13)
                Anode ─── R13 (220Ω) ─── D1 (GPIO5)
Pin 3 (LIGHT) ─ Kollektor                       Pin 3 (LIGHT) ◄─ Kollektor

                     ILQ74 (U6)
Pin 7 (JETS) ─── Kollektor ─── Emitter → GND
                5kΩ ─── 5V ─── Kollektor
                5kΩ ─── 5V ─── Kollektor       Pin 7 (JETS) ◄─ Kollektor
                Anode ─── R14 (220Ω) ─── D2 (GPIO4)
                Anode ─── R15 (220Ω) ─── D0 (GPIO16)
Pin 8 (COOL) ─── Kollektor                      Pin 8 (COOL) ◄─ Kollektor
```

**Vereinfachte Darstellung (pro Taste):**
```
D7 ─── R12 (220Ω) ─┬─ Anode  ]
                    └─ Kathode]─ GND   (ILQ74 LED-Seite)
                       
5V ─── R1 (5kΩ) ────── Kollektor ]─── J1 Pin 2 (WARM)
                        Emitter   ]─── GND   (ILQ74 Transistor-Seite)
```

**Spannungsteiler CLK/DATA (5V → 3,3V):**
```
VL260 Pin 6 (5V CLK) ─── R16 (1kΩ) ─┬─── R2 (220Ω) ─── D5 (3,3V)
                                       └─── R17 (2kΩ) ─── GND

Spannung am Knoten = 5V × 2kΩ/(1kΩ+2kΩ) = 3,33V ✓
```

**Funktionsweise der Optokoppler:**
- **Ruhezustand:** GPIO LOW → LED aus → Transistor sperrt → Kollektor HIGH (über 5kΩ)
- **Tastendruck:** GPIO HIGH → LED leuchtet → Transistor leitet → Kollektor LOW → Taste aktiv
- 220Ω begrenzen den LED-Strom (~15mA bei 3,3V)
- 5kΩ Pull-Ups halten den Ausgang im Ruhezustand auf 5V (HIGH = Taste nicht gedrückt)

### VL260 Display-Protokoll

Das VL260-Bedienfeld überträgt seinen Display-Inhalt als **24-Bit serielles Protokoll**:

- **Taktrate:** ~10 kHz (Clock auf Pin 6)
- **Frame-Rate:** ~50 Frames/Sekunde
- **Frame-Lücke:** >3000 µs zwischen Frames (zur Synchronisation)
- **Daten:** 24 Bits pro Frame, MSB first

**Frame-Aufbau (24 Bit):**

```
Bit  23..17  |  16..10  |  9..3    |  2..0
─────────────┼──────────┼──────────┼────────
7-Seg Ziffer1| 7-Seg Z2 | 7-Seg Z3 | Status
(Zehner)     | (Einer)  | (Sonder) | Flags
```

**Status-Bits (Bit 2..0):**
- Heizung, Jets, Licht, Prüfsumme (CHECKSUM_MASK = 0x4B)

### 7-Segment Dekodierung

Das Display zeigt Temperaturen, Modi und Fehlercodes als 7-Segment-Zeichen:

```
     ─ a ─
    |     |
    f     b
    |     |
     ─ g ─
    |     |
    e     c
    |     |
     ─ d ─
```

| Segment-Bits (gfedcba) | Zeichen | Beispiel |
|-------------------------|---------|----------|
| 0b1111110 | 0 | Temperatur |
| 0b0110000 | 1 | Temperatur |
| 0b1101101 | 2 | Temperatur |
| 0b1011011 | 5 / S | "SL" = Sleep |
| 0b1001111 | E | "Ec" = ECO |
| 0b1110111 | A | Fehlercode |
| 0b0110111 | H | "HH" = Übertemperatur |
| 0b0001110 | L | "SL" = Sleep |

---

## English

### Topology

The ESP8266 is connected **inline** between the VL260 display and GS100 controller board — each side has its own RJ45 socket:

```
VL260 Display ── J1-Display (RJ45) ── [ESP8266 + ILQ74] ── J2-ControlBoard (RJ45) ── GS100 Board
```

- **Display reading (passive):** Clock + Data are tapped from the bus (via voltage divider to 3.3V)
- **Buttons (active):** ESP drives optocouplers that simulate button presses

### Bill of Materials (BOM)

| Component | Qty | Description |
|-----------|-----|-------------|
| Wemos D1 mini | 1 | ESP8266 development board |
| ILQ74 Quad Optocoupler DIP16 | 2 | 4 channels each, galvanic isolation (Vishay or equivalent) |
| Resistor 220Ω | 6 | LED-side current limiting + GPIO protection |
| Resistor 1kΩ | 2 | Voltage divider CLK/DATA series |
| Resistor 2kΩ | 2 | Voltage divider CLK/DATA pull-down |
| Resistor 5kΩ | 4 | Pull-up optocoupler output side (5V) |
| RJ45 socket | 2 | J1 → Display, J2 → GS100 board |
| Micro-USB cable | 1 | ESP8266 power supply |

> Alternative to 2× ILQ74: 8× PC817 single optocouplers (omit DIP socket)

### ESP8266 Pin Assignment

```
Wemos D1 Mini:

  D5 (GPIO14) ── Clock Input    (via voltage divider + 220Ω)
  D6 (GPIO12) ── Data Input     (via voltage divider + 220Ω)
  D7 (GPIO13) ── Warm Button    (via ILQ74 U5, 220Ω)
  D0 (GPIO16) ── Cool Button    (via ILQ74 U6, 220Ω)  ← D8 has internal pull-down!
  D1 (GPIO5)  ── Light Button   (via ILQ74 U5, 220Ω)
  D2 (GPIO4)  ── Jets Button    (via ILQ74 U6, 220Ω)
  5V          ── 5V Bus         (from J1 Pin 1)
  GND         ── Ground         (from J1/J2 Pin 4)
```

> **Note:** D8 (GPIO15) has an internal pull-down on the Wemos D1 mini which interferes with the optocoupler output. Therefore **D0 (GPIO16)** is used for the Cool button.

### RJ45 Connector Pinout

<img src="../extras/docs/RJ45-jack.png" width="300">

| RJ45 Pin | Function | J1 (Display) | J2 (ControlBoard) |
|----------|----------|-------------|-------------------|
| 1 | 5V DC | Input | Input |
| 2 | Button Warm | ▶ Optocoupler U5 ch1 collector | Optocoupler U5 ch1 collector |
| 3 | Button Light | ▶ Optocoupler U5 ch2 collector | Optocoupler U5 ch2 collector |
| 4 | GND | Ground | Ground |
| 5 | Display Data | ▶ Voltage divider → D6 | Pass-through |
| 6 | Display Clock | ▶ Voltage divider → D5 | Pass-through |
| 7 | Button Jets | ▶ Optocoupler U6 ch1 collector | Optocoupler U6 ch1 collector |
| 8 | Button Cool | ▶ Optocoupler U6 ch2 collector | Optocoupler U6 ch2 collector |

> **Note:** D8 (GPIO15) has an internal pull-down on the Wemos D1 mini which interferes with the optocoupler output. Therefore **D0 (GPIO16)** is used for the Cool button.

### Wiring Diagram

```
GS100 (J2)          ESP8266 Wemos D1 mini          VL260 Display (J1)
==========          =====================          =================

Pin 4 (GND) ─────────────── GND ─────────────────── Pin 4 (GND)
Pin 1 (5V)  ─────────────── 5V  ─────────────────── Pin 1 (5V)

                ┌─ R16 (1kΩ) ─┬─ R2 (220Ω) ─── D5 (GPIO14)
Pin 6 (CLK) ───┤              └─ R17 (2kΩ) ─── GND
                └──────────────────────────────── Pin 6 (CLK)

                ┌─ R18 (1kΩ) ─┬─ R3 (220Ω) ─── D6 (GPIO12)
Pin 5 (DATA) ──┤              └─ R19 (2kΩ) ─── GND
                └──────────────────────────────── Pin 5 (DATA)

Button channels — simplified per button:

D7 (GPIO13) ─ R12(220Ω) ─ [ILQ74 U5 LED+] ─ [LED-] ─ GND
                            [ILQ74 U5 C] ─── 5kΩ ─── 5V
                            [ILQ74 U5 C] ─── J1 Pin 2 (WARM)  ─── J2 Pin 2

D1 (GPIO5)  ─ R13(220Ω) ─ [ILQ74 U5 LED+] ─ [LED-] ─ GND
                            [ILQ74 U5 C] ─── 5kΩ ─── 5V
                            [ILQ74 U5 C] ─── J1 Pin 3 (LIGHT) ─── J2 Pin 3

D2 (GPIO4)  ─ R14(220Ω) ─ [ILQ74 U6 LED+] ─ [LED-] ─ GND
                            [ILQ74 U6 C] ─── 5kΩ ─── 5V
                            [ILQ74 U6 C] ─── J1 Pin 7 (JETS)  ─── J2 Pin 7

D0 (GPIO16) ─ R15(220Ω) ─ [ILQ74 U6 LED+] ─ [LED-] ─ GND
                            [ILQ74 U6 C] ─── 5kΩ ─── 5V
                            [ILQ74 U6 C] ─── J1 Pin 8 (COOL)  ─── J2 Pin 8
```

**Voltage divider CLK/DATA (5V → 3.3V):**
```
VL260 Pin 6 (5V CLK) ─── R16 (1kΩ) ─┬─── R2 (220Ω) ─── D5 (3.3V)
                                       └─── R17 (2kΩ) ─── GND

Voltage at node = 5V × 2kΩ/(1kΩ+2kΩ) = 3.33V ✓
Same circuit for DATA: R18(1kΩ) + R19(2kΩ) + R3(220Ω) → D6
```

**How optocouplers work:**
- **Idle:** GPIO LOW → LED off → transistor blocks → collector HIGH (via 5kΩ)
- **Press:** GPIO HIGH → LED on → transistor conducts → collector LOW → button active
- 220Ω limits LED current (~15mA at 3.3V)
- 5kΩ pull-ups hold output HIGH at rest (HIGH = button not pressed)

### VL260 Display Protocol

The VL260 panel transmits its display content as a **24-bit serial protocol**:

- **Clock rate:** ~10 kHz (clock on Pin 6)
- **Frame rate:** ~50 frames/second
- **Frame gap:** >3000 µs between frames (for synchronization)
- **Data:** 24 bits per frame, MSB first

**Frame structure (24 bits):**

```
Bit  23..17  |  16..10  |  9..3    |  2..0
─────────────┼──────────┼──────────┼────────
7-Seg Digit1 | 7-Seg D2 | 7-Seg D3 | Status
(Tens)       | (Ones)   | (Special)| Flags
```

**Status bits (Bit 2..0):**
- Heater, Jets, Light, Checksum (CHECKSUM_MASK = 0x4B)

### 7-Segment Decoding

The display shows temperatures, modes, and error codes as 7-segment characters:

```
     ─ a ─
    |     |
    f     b
    |     |
     ─ g ─
    |     |
    e     c
    |     |
     ─ d ─
```

| Segment bits (gfedcba) | Character | Usage |
|-------------------------|-----------|-------|
| 0b1111110 | 0 | Temperature |
| 0b0110000 | 1 | Temperature |
| 0b1101101 | 2 | Temperature |
| 0b1011011 | 5 / S | "SL" = Sleep mode |
| 0b1001111 | E | "Ec" = ECO mode |
| 0b1110111 | A | Error code |
| 0b0110111 | H | "HH" = Over-temperature |
| 0b0001110 | L | "SL" = Sleep mode |
