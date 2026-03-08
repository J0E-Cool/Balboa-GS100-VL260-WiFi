# Hardware / Hardware-Aufbau

[English](#english) | [Deutsch](#deutsch)

---

## Deutsch

### Übersicht

Das System besteht aus einem **ESP8266 Wemos D1 mini**, der über **Optokoppler** mit dem VL260-Bedienfeld des Balboa GS100 Controllers verbunden ist.

- **Eingänge** (Display): Clock + Data vom VL260 → ESP liest die 24-Bit-Frames
- **Ausgänge** (Tasten): ESP → Optokoppler → simuliert Tastendruck auf dem VL260

### Stückliste / BOM

| Bauteil | Anzahl | Beschreibung |
|---------|--------|--------------|
| Wemos D1 mini | 1 | ESP8266 Entwicklungsboard |
| Optokoppler PC817 | 4 | Galvanische Trennung für Tastenausgänge |
| Widerstand 220Ω | 4 | LED-Seite der Optokoppler |
| Widerstand 10kΩ | 4 | Pull-Up Ausgangsseite Optokoppler |
| RJ45-Buchse oder Kabel | 1 | Anschluss an VL260-Stecker |
| Micro-USB Kabel | 1 | Stromversorgung ESP8266 |

### Pin-Belegung ESP8266

```
Wemos D1 Mini Pin-Belegung:

  D5 (GPIO14) ── Clock Input      (vom VL260 Pin 6)
  D6 (GPIO12) ── Data Input       (vom VL260 Pin 5)
  D7 (GPIO13) ── Warm Button      (über Optokoppler)
  D0 (GPIO16) ── Cool Button      (über Optokoppler)
  D1 (GPIO5)  ── Light Button     (über Optokoppler)
  D2 (GPIO4)  ── Jets Button      (über Optokoppler)
  LED_BUILTIN ── Status LED       (D4/GPIO2)
  GND         ── Gemeinsame Masse (VL260 Pin 4)
```

> **Hinweis:** D0 (GPIO16) wird für Cool verwendet, weil D8 einen internen Pull-Down hat, der Probleme verursacht.

### RJ45-Steckerbelegung (VL260-Anschluss)

<img src="../extras/docs/RJ45-jack.png" width="300">

| RJ45 Pin | Funktion | ESP Pin | Richtung |
|----------|----------|---------|----------|
| 1 | 5V DC | — | Stromversorgung |
| 2 | Button Warm | D7 (GPIO13) | Ausgang (via Optokoppler) |
| 3 | Button Light | D1 (GPIO5) | Ausgang (via Optokoppler) |
| 4 | GND | GND | Masse |
| 5 | Display Data | D6 (GPIO12) | Eingang |
| 6 | Display Clock | D5 (GPIO14) | Eingang (Interrupt) |
| 7 | Button Jets | D2 (GPIO4) | Ausgang (via Optokoppler) |
| 8 | Button Cool | D0 (GPIO16) | Ausgang (via Optokoppler) |

### Schaltplan

```
VL260 RJ45                    ESP8266 Wemos D1 mini
==========                    =====================

Pin 6 (CLK) ────────────────► D5 (GPIO14)   Clock-Eingang (Interrupt)
Pin 5 (DATA) ───────────────► D6 (GPIO12)   Daten-Eingang

Pin 4 (GND) ────────────────► GND           Gemeinsame Masse

                   220Ω     PC817
Pin 2 (WARM) ◄──┤├──[LED|PHO]──┤── D7 (GPIO13)
                              └── 10kΩ → 3.3V

                   220Ω     PC817
Pin 3 (LIGHT) ◄──┤├──[LED|PHO]──┤── D1 (GPIO5)
                              └── 10kΩ → 3.3V

                   220Ω     PC817
Pin 7 (JETS) ◄──┤├──[LED|PHO]──┤── D2 (GPIO4)
                              └── 10kΩ → 3.3V

                   220Ω     PC817
Pin 8 (COOL) ◄──┤├──[LED|PHO]──┤── D0 (GPIO16)
                              └── 10kΩ → 3.3V
```

**Funktionsweise der Optokoppler:**
- **Ruhezustand:** ESP GPIO = LOW → Optokoppler-LED aus → Transistor sperrt → Taste nicht gedrückt
- **Tastendruck:** ESP GPIO = HIGH → Optokoppler-LED leuchtet → Transistor leitet → Taste gedrückt
- Die 220Ω-Widerstände begrenzen den Strom durch die Optokoppler-LED
- Die 10kΩ-Widerstände dienen als Pull-Up auf der Ausgangsseite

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

### Overview

The system consists of a **Wemos D1 mini (ESP8266)** connected to the VL260 topside panel of the Balboa GS100 controller via **optocouplers**.

- **Inputs** (Display): Clock + Data from VL260 → ESP reads 24-bit frames
- **Outputs** (Buttons): ESP → optocouplers → simulates button presses on VL260

### Bill of Materials (BOM)

| Component | Qty | Description |
|-----------|-----|-------------|
| Wemos D1 mini | 1 | ESP8266 development board |
| Optocoupler PC817 | 4 | Galvanic isolation for button outputs |
| Resistor 220Ω | 4 | Optocoupler LED side current limiting |
| Resistor 10kΩ | 4 | Pull-up on optocoupler output side |
| RJ45 jack or cable | 1 | Connection to VL260 connector |
| Micro-USB cable | 1 | ESP8266 power supply |

### ESP8266 Pin Assignment

```
Wemos D1 Mini Pin Assignment:

  D5 (GPIO14) ── Clock Input      (from VL260 Pin 6)
  D6 (GPIO12) ── Data Input       (from VL260 Pin 5)
  D7 (GPIO13) ── Warm Button      (via optocoupler)
  D0 (GPIO16) ── Cool Button      (via optocoupler)
  D1 (GPIO5)  ── Light Button     (via optocoupler)
  D2 (GPIO4)  ── Jets Button      (via optocoupler)
  LED_BUILTIN ── Status LED       (D4/GPIO2)
  GND         ── Common ground    (VL260 Pin 4)
```

> **Note:** D0 (GPIO16) is used for Cool because D8 has an internal pull-down that causes issues.

### RJ45 Connector Pinout (VL260 Connection)

<img src="../extras/docs/RJ45-jack.png" width="300">

| RJ45 Pin | Function | ESP Pin | Direction |
|----------|----------|---------|-----------|
| 1 | 5V DC | — | Power |
| 2 | Button Warm | D7 (GPIO13) | Output (via optocoupler) |
| 3 | Button Light | D1 (GPIO5) | Output (via optocoupler) |
| 4 | GND | GND | Ground |
| 5 | Display Data | D6 (GPIO12) | Input |
| 6 | Display Clock | D5 (GPIO14) | Input (Interrupt) |
| 7 | Button Jets | D2 (GPIO4) | Output (via optocoupler) |
| 8 | Button Cool | D0 (GPIO16) | Output (via optocoupler) |

### Wiring Diagram

```
VL260 RJ45                    ESP8266 Wemos D1 mini
==========                    =====================

Pin 6 (CLK) ────────────────► D5 (GPIO14)   Clock input (interrupt)
Pin 5 (DATA) ───────────────► D6 (GPIO12)   Data input

Pin 4 (GND) ────────────────► GND           Common ground

                   220Ω     PC817
Pin 2 (WARM) ◄──┤├──[LED|PHO]──┤── D7 (GPIO13)
                              └── 10kΩ → 3.3V

                   220Ω     PC817
Pin 3 (LIGHT) ◄──┤├──[LED|PHO]──┤── D1 (GPIO5)
                              └── 10kΩ → 3.3V

                   220Ω     PC817
Pin 7 (JETS) ◄──┤├──[LED|PHO]──┤── D2 (GPIO4)
                              └── 10kΩ → 3.3V

                   220Ω     PC817
Pin 8 (COOL) ◄──┤├──[LED|PHO]──┤── D0 (GPIO16)
                              └── 10kΩ → 3.3V
```

**How optocouplers work:**
- **Idle:** ESP GPIO = LOW → optocoupler LED off → transistor blocks → button not pressed
- **Press:** ESP GPIO = HIGH → optocoupler LED on → transistor conducts → button pressed
- 220Ω resistors limit current through the optocoupler LED
- 10kΩ resistors serve as pull-ups on the output side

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
