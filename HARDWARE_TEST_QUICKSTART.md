# Hardware Test - Quick Start

**Datum:** 8. Februar 2026  
**Zweck:** Schnellstart für Hardware-Verifikation  
**Dauer:** 5-10 Minuten

---

## 🚀 Schnellstart (3 Schritte)

### Schritt 1: Hardware-Test Firmware flashen

```bash
cd /home/markus/maker-sachen/whirlpool/Balboa-GS100
make hardware-test-upload
```

Oder mit dem Python Launcher:

```bash
./launch_hardware_test.py upload
```

### Schritt 2: Serial Monitor öffnen

```bash
make hardware-test-monitor
```

Oder:

```bash
./launch_hardware_test.py monitor
```

### Schritt 3: Mit Oszilloskop/Logic Analyzer beobachten

**Wichtigste Pins:**
- **D5 (GPIO14)** - CLK - Frequenz-Tests → Oszi Kanal 1
- **D1 (GPIO5)** - WARM - Button-Test → Oszi Kanal 2
- **GND** - Masse → Oszi Masse

**Erwartung:**
- Automatischer Durchlauf von 7 Test-Modi
- Jeder Modus läuft 10 Sekunden
- Serial Monitor zeigt aktiven Modus an

---

## 📊 Test-Modi im Überblick

| Modus | Name | Was passiert | Oszi-Einstellung |
|-------|------|--------------|------------------|
| 1 | Pin Sweep | Jeder Pin 1s HIGH | 500ms/div, 1V/div |
| 2 | Frequency | 1Hz, 10Hz, 100Hz, 1kHz auf D5 | Je nach Frequenz |
| 3 | Button Sim | Alle Buttons 120ms LOW | 100ms/div, 1V/div |
| 4 | Input Monitor | D6 Monitoring | Manueller Test |
| 5 | All High | Alle Pins 3.3V | DC, 1V/div |
| 6 | All Low | Alle Pins 0V | DC, 100mV/div |
| 7 | Blink | Alle Pins blinken sync | 100ms/div, 1V/div |

---

## 🎯 Basis-Checks (ohne Oszilloskop)

**Nur mit Serial Monitor:**

```bash
# Im Serial Monitor eingeben:
STATUS    # Zeigt Pin-Zustände
INFO      # Zeigt ESP8266 System-Info
1-7       # Springe zu Test-Modus
NEXT      # Nächster Modus
RESTART   # Von vorne starten
```

**Was du sehen solltest:**

```
========================================
MODE: PIN SWEEP
Each pin goes HIGH for 1 second
Watch: One pin active at a time
Expected: HIGH = 3.3V, LOW = 0V
========================================

[PIN SWEEP] CLK(D5) -> HIGH
[PIN SWEEP] WARM(D1) -> HIGH
[PIN SWEEP] COOL(D2) -> HIGH
...
```

✅ **ERFOLG wenn:**
- Serial Monitor zeigt Modi-Wechsel
- Built-in LED blinkt (1x pro Sekunde)
- Keine Error-Meldungen

---

## 🔬 Oszilloskop Quick-Checks

### Check 1: Pin funktioniert (Modus 1 - Pin Sweep)

**Setup:**
- Oszi Kanal 1 → D5 (CLK)
- Oszi Masse → GND
- Zeitbasis: 500ms/div
- Spannung: 1V/div

**Erwartung:**
```
3.3V ────┐     ┌─────┐     ┌─────
         │     │     │     │
         │ 1s  │ 1s  │ 1s  │
0V       └─────┘     └─────┘
```

✅ **ERFOLG:** Pin geht auf 3.3V für 1 Sekunde

---

### Check 2: Signal-Qualität (Modus 2 - 1 kHz)

**Setup:**
- Kanal 1 → D5 (CLK)
- Zeitbasis: 200µs/div
- Spannung: 1V/div
- Trigger: Steigende Flanke, 1.5V

**Nach 21 Sekunden** (Modus 2, 1kHz):

**Erwartung:**
```
3.3V ┌─┐ ┌─┐ ┌─┐ ┌─┐
     │ │ │ │ │ │ │ │
0V   ┘ └─┘ └─┘ └─┘ └─
     |--1ms--|
```

✅ **ERFOLG:** 
- Frequenz: 1 kHz (1ms Periode)
- Duty Cycle: 50%
- Amplitude: 3.3V
- Rise Time: < 1µs

---

### Check 3: Button-Schaltung (Modus 3)

**Setup:**
- Kanal 1 → D1 (WARM)
- Zeitbasis: 100ms/div
- Trigger: Fallende Flanke

**Nach 31 Sekunden** (Modus 3):

**Erwartung:**
```
3.3V ────┐         ┌────
         │         │
         │ 120ms   │
0V       └─────────┘
```

✅ **ERFOLG:**
- 120ms LOW-Puls
- Saubere Flanken
- Kein Prellen

---

## ⚡ Häufige Probleme

### Problem: Kein Serial Output
```bash
# Lösung 1: Reset drücken
# Lösung 2: USB neu verbinden
# Lösung 3: Port prüfen
ls -l /dev/ttyUSB*
```

### Problem: Pin zeigt 0V statt 3.3V
**Mögliche Ursachen:**
- Pin mit GND verbunden (kurzgeschlossen)
- Zu hohe Last (> 12mA)
- Beschädigter GPIO

**Test:**
```bash
# Im Serial Monitor:
STATUS   # Prüfe, welche Pins HIGH/LOW sind
5        # Gehe zu Modus 5 (All High)
```

Dann mit Multimeter jeden Pin einzeln messen.

### Problem: Oszilloskop zeigt nur Rauschen
**Lösung:**
- Oszi-Masse korrekt mit ESP GND verbinden
- Probe Compensation einstellen (10:1 Probe)
- Trigger richtig setzen (steigende Flanke, 1.5V)

---

## 📦 Zurück zur Normal-Firmware

Wenn Hardware-Test abgeschlossen:

```bash
make upload
```

Oder:

```bash
./launch_hardware_test.py restore
```

Dies flasht die normale Balboa-Firmware zurück.

---

## 🔍 Detaillierte Messungen

Für ausführliche Tests siehe: [HARDWARE_TEST_GUIDE.md](HARDWARE_TEST_GUIDE.md)

**Umfasst:**
- Alle 7 Test-Modi im Detail
- Logic Analyzer Setup
- Signal-Qualität Messungen
- Troubleshooting Guide
- ESP8266 Pin-Spezifikationen

---

## ✅ Test-Ergebnis Checkliste

**Minimal (für "Schaltung funktioniert"):**
- [ ] Serial Monitor zeigt Modi
- [ ] Pin Sweep: D5 geht auf 3.3V
- [ ] STATUS Kommando funktioniert

**Empfohlen (mit Oszilloskop):**
- [ ] Alle Pins erreichen 3.3V (Modus 5)
- [ ] 1 kHz Signal sauber (Modus 2)
- [ ] Button-Pulse 120ms (Modus 3)

**Vollständig (vor Spa-Anschluss):**
- [ ] Alle 7 Modi getestet
- [ ] Signal-Qualität geprüft (Rise/Fall Time)
- [ ] Input-Pin (D6) reagiert auf Test-Signal
- [ ] Keine Kurzschlüsse, alle Spannungen korrekt

---

**Viel Erfolg! 🎉**

Bei Fragen: [HARDWARE_TEST_GUIDE.md](HARDWARE_TEST_GUIDE.md) oder Serial Monitor `HELP` Kommando.
