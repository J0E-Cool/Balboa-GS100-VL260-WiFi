#include "Balboa_VL260_Interface.h"

/* ============ Static ============ */
BalboaVL260_Interface* BalboaVL260_Interface::instance = nullptr;

/* ============ Konstruktor ============ */

BalboaVL260_Interface::BalboaVL260_Interface(
    uint8_t clk,
    uint8_t data,
    uint8_t btnWarm,
    uint8_t btnCool,
    uint8_t btnLight,
    uint8_t btnJets,
    bool debug
) :
    clkPin(clk),
    dataPin(data),
    btnWarmPin(btnWarm),
    btnCoolPin(btnCool),
    btnLightPin(btnLight),
    btnJetsPin(btnJets),
    frameReady(false),
    inFrame(false),
    bitCounter(0),
    lastClockMicros(0),
    debugEnabled(debug)
{
    state.lastTemperature = 0;
    state.temperatureValid = false;
    state.targetTemperature = 0;
    state.displayText = "";
    state.statusMessage = "";
    state.statusMeaning = "";
    state.jets = false;
    state.light = false;
    state.heater = false;
    state.spaMode = MODE_UNKNOWN;
    state.inSetMode = false;
    state.frameValid = false;
    state.frameStability = 0;
    state.manualTargetTemp = 26;       // Default 26°C
    state.temperatureFromSpa = false;  // Start ohne Spa-Verbindung

    instance = this;
}

/* ============ Setup ============ */

void BalboaVL260_Interface::begin() {
    pinMode(clkPin, INPUT);
    pinMode(dataPin, INPUT);

    // Button-Pins: OUTPUT LOW = Ruhezustand (Optokoppler aus → PCB sieht GND = Taste nicht gedrückt)
    // Taste drücken = OUTPUT HIGH (Optokoppler an → PCB sieht 5V = Taste gedrückt)
    pinMode(btnWarmPin,  OUTPUT);  digitalWrite(btnWarmPin,  LOW);
    pinMode(btnCoolPin,  OUTPUT);  digitalWrite(btnCoolPin,  LOW);
    pinMode(btnLightPin, OUTPUT);  digitalWrite(btnLightPin, LOW);
    pinMode(btnJetsPin,  OUTPUT);  digitalWrite(btnJetsPin,  LOW);

    attachInterrupt(digitalPinToInterrupt(clkPin), clockISR, RISING);
}

/* ============ Loop ============ */

void BalboaVL260_Interface::loop() {
    if (frameReady) {
        decodeFrame();
        frameReady = false;
        attachInterrupt(digitalPinToInterrupt(clkPin), clockISR, RISING);
    }

    // Diagnostics: print CLK pulse count every second
    uint32_t now = millis();
    if (debugEnabled && (now - lastPulseDiagTime >= 1000)) {
        uint32_t pulses = isrPulseCount;
        isrPulseCount = 0;
        Serial.printf("[CLK] Pulse/s: %u  frameReady=%d  bitCounter=%d\n",
            pulses, (int)frameReady, (int)bitCounter);
        lastPulseDiagTime = now;
    }

    // queryCurrentMode() state machine:
    // We pressed COOL+LIGHT once → the spa cycled to the NEXT mode and shows it on display.
    // From the displayed (next) mode we can derive the PREVIOUS (=actual) mode.
    // Cycle: ECO → SLEEP → STANDARD → ECO
    // So if display shows SLEEP, actual mode was ECO etc.
    // We do NOT cycle back (that caused the LIGHT toggle bug).
    // Instead we accept being one step forward and record the correct current mode.
    if (modeQueryPending) {
        bool modeDetected = (state.spaMode != MODE_UNKNOWN);
        bool timedOut = (now - modeQueryStartTime >= 3000);
        if (modeDetected || timedOut) {
            modeQueryPending = false;
            if (modeDetected) {
                // state.spaMode contains the NEXT mode (what the display showed).
                // Derive the PREVIOUS (actual before our press) mode from the cycle:
                SpaMode previousMode = MODE_UNKNOWN;
                if (state.spaMode == MODE_SLEEP)    previousMode = MODE_ECO;      // ECO → SLEEP
                else if (state.spaMode == MODE_STANDARD) previousMode = MODE_SLEEP; // SLEEP → STANDARD
                else if (state.spaMode == MODE_ECO)      previousMode = MODE_STANDARD; // STANDARD → ECO
                
                if (debugEnabled)
                    Serial.println("[Mode] queryCurrentMode: Display zeigt " + modeToString(state.spaMode) + 
                                   " → vorheriger Modus war " + modeToString(previousMode) +
                                   " → bleibe bei " + modeToString(state.spaMode));
                // We keep state.spaMode as-is (the new mode after cycling).
                // The spa is now in this mode, and that's the truth.
            } else {
                if (debugEnabled) Serial.println("[Mode] queryCurrentMode: Timeout, Modus unbekannt");
            }
        }
    }

    // Hold-Timeout: Sicherheits-Auto-Release nach BUTTON_HOLD_TIMEOUT_MS
    if (holdWarmActive && (now - holdWarmStartTime >= BUTTON_HOLD_TIMEOUT_MS)) {
        holdWarm(false);
        if (debugEnabled) Serial.println("[Hold] WARM Auto-Release (Timeout)");
    }
    if (holdCoolActive && (now - holdCoolStartTime >= BUTTON_HOLD_TIMEOUT_MS)) {
        holdCool(false);
        if (debugEnabled) Serial.println("[Hold] COOL Auto-Release (Timeout)");
    }

    // Temperature staleness: wenn in ECO/SLEEP idle keine Temp-Frames kommen,
    // nach 120s temperatureFromSpa zurücksetzen (Display zeigt nur Modus-Text)
    if (state.temperatureFromSpa && lastStableTempTime > 0 && (now - lastStableTempTime >= TEMP_STALE_TIMEOUT_MS)) {
        state.temperatureFromSpa = false;
        consecutiveTempFrames = 0;
        if (debugEnabled) Serial.println("[Temp] Keine Temperatur seit 15s → temperatureFromSpa=false");
    }
}

/* ============ ISR ============ */

void IRAM_ATTR BalboaVL260_Interface::clockISR() {
    if (!instance) return;

    instance->isrPulseCount++;  // Diagnostics
    instance->inFrame = true;
    uint32_t now = micros();

    if (now - instance->lastClockMicros > FRAME_GAP_US) {
        instance->bitCounter = 0;
    }

    instance->lastClockMicros = now;

    if (instance->bitCounter < DISPLAY_BITS) {
        instance->buffer[instance->bitCounter++] =
            digitalRead(instance->dataPin);
        // Nach dem letzten Bit: Frame komplett, kein 25. Puls abwarten
        if (instance->bitCounter == DISPLAY_BITS) {
            instance->frameReady = true;
            instance->inFrame = false;
            detachInterrupt(digitalPinToInterrupt(instance->clkPin));
        }
    }
}

/* ============ Dekodierung ============ */

void BalboaVL260_Interface::decodeFrame() {
    // Priority 1: Frame Validation (checksum)
    if (!validateFrame(0)) {
        if (debugEnabled) {
            Serial.println("DEBUG: Discarding invalid frame (failed checksum)");
        }
        return;  // Discard invalid frame
    }
    
    state.frameValid = true;
    
    uint8_t s1 = 0, s2 = 0, s3 = 0;

    for (int i = 0; i < 7; i++) s1 = (s1 << 1) | buffer[i];
    for (int i = 7; i < 14; i++) s2 = (s2 << 1) | buffer[i];
    for (int i = 14; i < 21; i++) s3 = (s3 << 1) | buffer[i];

    // Bit 2 von s1 (0x04) ist ein Indikator-Bit (z.B. Celsius-/Heizungsanzeige),
    // kein Segment-Bit – für die Anzeigeerkennung ignorieren.
    uint8_t s1_display = s1 & ~0x04;

    // Decode temperature candidate from this frame
    char seg2 = decode7Seg(s2);
    char seg3 = decode7Seg(s3);
    int16_t tempCandidate = -1;
    if (isdigit(seg2) && isdigit(seg3)) {
        tempCandidate = (seg2 - '0') * 10 + (seg3 - '0');
    }

    // Check for 0x00 in both s2 and s3 - indicates blank/zero display
    bool isZeroDisplay = (s2 == 0x00 && s3 == 0x00);
    
    // Blinking detection: alternating between 0x00 (blank) and a valid temperature
    // This happens when user presses temp button - display shows set temperature with blinking
    // Guard: only track after stable temperature has been established (avoids boot false-positives)
    if (isZeroDisplay && state.temperatureFromSpa) {
        // Blank display frame → entering/continuing set mode blink
        lastZeroSeenTime = millis();
        inSetModeDetected = true;
        justSawBlank = true;
        if (setTempCandidate >= 0) {
            state.inSetMode = true;
            if (debugEnabled) {
                Serial.println("[SetMode] Blinking detected (blank frame after temp) - set mode active");
            }
        }
    } else if (tempCandidate >= 0 && inSetModeDetected) {
        // Temperature frame while tracking set mode.
        // Only read as "target temperature" if it directly follows a blank frame.
        // Once set mode ends, the spa shows the current temperature without blank frames;
        // those must NOT overwrite manualTargetTemp.
        if (justSawBlank) {
            setTempCandidate = tempCandidate;
            state.inSetMode = true;
            if (setTempCandidate != state.manualTargetTemp) {
                setManualTargetTemperature(setTempCandidate);  // fires onManualTargetTempChanged
            }
            if (debugEnabled) {
                Serial.println("[SetMode] Blinking: Temp=" + String(tempCandidate) + " (alternating with blanks)");
            }
        }
        justSawBlank = false;
    } else {
        justSawBlank = false;
    }
    
    // Check if we should exit set mode (no zero/temp alternation for 2 seconds)
    if (inSetModeDetected && (millis() - lastZeroSeenTime >= SET_MODE_TIMEOUT_MS)) {
        inSetModeDetected = false;
        state.inSetMode = false;
        setTempCandidate = -1;
        if (debugEnabled) {
            Serial.println("[SetMode] Timeout - exited set mode (no blinking pattern for 2s)");
        }
    }

    // Priority 3: Heater Hysteresis - update before using
    // Bit 2 von s1 (0x04) = buffer[4] ist der Heizer-Status-Bit.
    // Dasselbe Bit wird für die Segment-Dekodierung in s1_display maskiert.
    bool heaterBit = (s1 >> 2) & 0x1;
    updateHeaterHysteresis(heaterBit);

    // Extract status bits (but use debounced heater state)
    state.jets   = buffer[21];
    state.light  = buffer[22];
    // state.heater updated via updateHeaterHysteresis()

    // s1_display: Bit 2 (0x04) ist ein Indikator-Bit (Heizungslampe/Celsius-Punkt),
    // kein Segment-Zeichen – für Textdekodierung maskieren.
    char c1 = decode7Seg(s1_display);
    char c2 = decode7Seg(s2);
    char c3 = decode7Seg(s3);

    String txt = "";
    if (c1 != ' ') txt += c1;
    if (c2 != ' ') txt += c2;
    txt += c3;

    state.displayText = txt;

    // Priority 2: Stability Filtering - only publish stable temperatures
    int16_t candidateTemp = -1;
    
    /* Temperatur erkennen: zweistellig (" 37") oder einstellig ("  7") */
    if (c1 == ' ' && isDigit(c2) && isDigit(c3)) {
        candidateTemp = (c2 - '0') * 10 + (c3 - '0');
    } else if (c1 == ' ' && c2 == ' ' && isDigit(c3)) {
        candidateTemp = (c3 - '0');  // einstellig (z.B. 7°C beim Kaltstart)
    }
    if (candidateTemp >= 0 && !inSetModeDetected) {
        // Update stability and only publish when stable (never during target-temp adjustment)
        if (updateStability(candidateTemp, lastCandidateTemp, tempStability)) {
            state.lastTemperature = candidateTemp;
            state.temperatureValid = true;
            lastStableTempTime = millis();     // Reset staleness timer
            // Erst nach genügend aufeinanderfolgenden stabilen Frames vertrauen
            if (consecutiveTempFrames < 65535) consecutiveTempFrames++;
            if (consecutiveTempFrames >= TEMP_TRUST_THRESHOLD) {
                state.temperatureFromSpa = true;
                if (!targetTempInitialized) {
                    targetTempInitialized = true;
                    setManualTargetTemperature(candidateTemp);
                }
            }
        }
    } else if (inSetModeDetected) {
        consecutiveTempFrames = 0;  // Reset bei Nicht-Temp-Frames
        // Reset stability counter so we don't accidentally publish the set-temp value
        tempStability = 0;
        lastCandidateTemp = -1;
        state.temperatureValid = false;
    } else {
        consecutiveTempFrames = 0;  // Reset bei Nicht-Temp-Frames
        state.temperatureValid = false;
    }

    detectSpaMode(txt);
    detectStatusMessage(txt);
    checkAndPublishChanges();

    if (debugEnabled) {
        Serial.printf(
            "Display=%s Temp=%.1f (stability=%d) Jets=%d Light=%d Heater=%d Mode=%d Valid=%d  [s1=0x%02X s2=0x%02X s3=0x%02X]\n",
            txt.c_str(),
            state.lastTemperature,
            tempStability,
            state.jets,
            state.light,
            state.heater,
            state.spaMode,
            state.frameValid ? 1 : 0,
            s1, s2, s3
        );
    }
}

/* ============ 7-Segment Lookup ============ */

char BalboaVL260_Interface::decode7Seg(uint8_t b) {
    switch (b) {
        // Numbers
        case 0b0000000: return ' ';
        case 0b1111110: return '0';
        case 0b0110000: return '1';
        case 0b1101101: return '2';
        case 0b1111001: return '3';
        case 0b0110011: return '4';
        case 0b1011011: return '5';
        case 0b1011111: return '6';
        case 0b1110000: return '7';
        case 0b1111111: return '8';
        case 0b1110011: return '9';

        // Uppercase letters
        case 0b1110111: return 'A';
        case 0b1001110: return 'C';
        case 0b1001111: return 'E';
        case 0b1011110: return 'G';
        case 0b0110111: return 'H';
        case 0b0111100: return 'J';
        case 0b1010100: return 'M';
        case 0b1110110: return 'N';
        case 0b1100111: return 'P';
        case 0b1101011: return 'Q';
        case 0b1100110: return 'R';
        case 0b0111110: return 'U';
        case 0b0101010: return 'W';
        case 0b0001110: return 'L';

        // Lowercase letters
        case 0b1111101: return 'a';
        case 0b0011111: return 'b';
        case 0b0001101: return 'c';
        case 0b0111101: return 'd';
        case 0b1101111: return 'e';
        case 0b1000111: return 'f';
        case 0b0010111: return 'h';
        case 0b0000100: return 'I';  // I and i are identical on 7-segment
        case 0b0000001: return 'j';
        case 0b1010111: return 'k';
        case 0b0000110: return 'l';
        case 0b0010100: return 'm';
        case 0b0010101: return 'n';
        case 0b0011101: return 'o';
        case 0b0000101: return 'r';
        case 0b0001111: return 't';
        case 0b0011100: return 'u';
        case 0b0111011: return 'y';

        default: return '?';
    }
}

/* ============ Modus-Erkennung ============ */

void BalboaVL260_Interface::detectSpaMode(const String& t) {
    // Detect mode display patterns (2-character codes).
    // Note: 'S' and '5' are IDENTICAL on 7-segment displays (same segments).
    // The decoder returns '5' for that bit pattern, so:
    //   SLEEP    shows as "5L" (not "Sl")
    //   STANDARD shows as "5t" (not "St")
    //   ECO      shows as "Ec" (E is distinct from any digit)
    SpaMode detected = MODE_UNKNOWN;
    if (t == "Ec") {
        detected = MODE_ECO;
    }
    else if (t == "5t" || t == "St") {
        detected = MODE_STANDARD;
    }
    else if (t == "5L" || t == "Sl") {
        detected = MODE_SLEEP;
    }

    if (detected != MODE_UNKNOWN) {
        // Mode text visible on display → reset passive inference timer
        lastModeTextSeenTime = millis();
        passiveModeInferred = false;
        if (detected != state.spaMode) {
            state.spaMode = detected;
            if (debugEnabled) {
                const char* names[] = {"UNKNOWN", "ECO", "SLEEP", "STANDARD"};
                Serial.printf("[Mode] Detected: %s\n", names[(int)detected]);
            }
        }
    } else if (state.temperatureFromSpa && !passiveModeInferred && state.spaMode == MODE_UNKNOWN) {
        // No mode text seen. In STANDARD mode the display only shows temperature.
        // If we haven't seen any mode text since boot for PASSIVE_STD_TIMEOUT_MS → infer STANDARD.
        if (lastModeTextSeenTime == 0) {
            // Never seen mode text; use the time we first got temperature as baseline
            if (millis() >= PASSIVE_STD_TIMEOUT_MS) {
                passiveModeInferred = true;
                state.spaMode = MODE_STANDARD;
                if (debugEnabled)
                    Serial.println("[Mode] Passive: kein Modus-Text seit Boot → STANDARD");
            }
        }
    }
}

/* ============ Status Message Detection ============ */
/* Decodes 2-3 character display messages to human-readable meanings */

void BalboaVL260_Interface::detectStatusMessage(const String& txt) {
    // Clear previous status if any
    state.statusMessage = "";
    state.statusMeaning = "";

    // Filter out temperature displays (two-digit: " 37" or single-digit: "  7")
    if (txt.length() >= 2 && isdigit(txt[1]) && isdigit(txt[2])) {
        return;  // Two-digit temperature
    }
    if (txt.length() == 2 && txt[0] == ' ' && isdigit(txt[1])) {
        return;  // Single-digit temperature (e.g. "7" stored as " 7")
    }
    if (txt.length() == 1 && isdigit(txt[0])) {
        return;  // Single-digit temperature
    }

    // Two-character status messages (most common)
    if (txt.length() >= 2) {
        String code = txt.substring(0, 2);

        if (code == "--") {
            state.statusMessage = "--";
            state.statusMeaning = "Temperature unknown. After the pump has been running for 1 minute, the current water temperature will be displayed.";
        }
        else if (code == "HH") {
            state.statusMessage = "HH";
            state.statusMeaning = "Overheat - Heater. Sensor detected 118°F / 47.8°C. DO NOT ENTER WATER. Remove cover and allow cooling.";
        }
        else if (code == "OH") {
            state.statusMessage = "OH";
            state.statusMeaning = "Overheat - Water. Water temperature is 110°F / 43.5°C. DO NOT ENTER WATER. Should reset at 107°F / 41.7°C.";
        }
        else if (code == "SA") {
            state.statusMessage = "SA";
            state.statusMeaning = "Sensor A error. Spa is shut down. If persists, contact dealer.";
        }
        else if (code == "Sb") {
            state.statusMessage = "Sb";
            state.statusMeaning = "Sensor B error. Spa is shut down. If persists, contact dealer.";
        }
        else if (code == "Sn") {
            state.statusMessage = "Sn";
            state.statusMeaning = "Sensors out of balance. May be temporary. If flashing alone, spa is shut down.";
        }
        else if (code == "HL") {
            state.statusMessage = "HL";
            state.statusMeaning = "High-Low - Temperature difference between sensors. Possible water flow problem. Ensure pumps are primed.";
        }
        else if (code == "LF") {
            state.statusMessage = "LF";
            state.statusMeaning = "Low Flow - Persistent problem. Heater shut down. Press button to reset. Check water level and pump priming.";
        }
        else if (code == "dr") {
            state.statusMessage = "dr";
            state.statusMeaning = "Dry - Inadequate water, poor flow, or air bubbles in heater. Spa shut down for 15 min. Press button to reset.";
        }
        else if (code == "dy") {
            state.statusMessage = "dy";
            state.statusMeaning = "Dry - Inadequate water (third occurrence). Spa shut down. Press button to reset manually.";
        }
        else if (code == "IC") {
            state.statusMessage = "IC";
            state.statusMeaning = "Eis/Frost - Frost-Schutzfunktion aktiv. Anlage läuft automatisch bis >7.2°C.";
        }

        if (debugEnabled && !state.statusMessage.isEmpty()) {
            Serial.println("[Status] Code: " + state.statusMessage + " -> " + state.statusMeaning);
        }
    }
}

/* ============ Button Handling ============ */

void BalboaVL260_Interface::pressButton(uint8_t pin, uint16_t ms) {
    // Warte auf Ende des laufenden Frames (max. 500ms), damit kein Datenverlust passiert
    uint32_t start = millis();
    while (inFrame && millis() - start < 500) delay(1);

    if (debugEnabled) Serial.printf("[BTN] Pin %d HIGH for %dms\n", pin, ms);
    // HIGH = Taste gedrückt (Optokoppler aktiv → PCB sieht 5V)
    digitalWrite(pin, HIGH);
    delay(ms);
    // LOW = Ruhezustand (Optokoppler aus → PCB sieht GND)
    digitalWrite(pin, LOW);
    if (debugEnabled) Serial.printf("[BTN] Pin %d LOW (released)\n", pin);
    // Kein pinMode-Wechsel nötig: Pins bleiben dauerhaft OUTPUT (gesetzt in begin())
}

void BalboaVL260_Interface::pressWarm()  { pressButton(btnWarmPin); }
void BalboaVL260_Interface::pressCool()  { pressButton(btnCoolPin); }
void BalboaVL260_Interface::pressLight() { pressButton(btnLightPin); }
void BalboaVL260_Interface::pressJets()  { pressButton(btnJetsPin); }

void BalboaVL260_Interface::holdWarm(bool hold) {
    if (hold == holdWarmActive) return;  // Keine Änderung
    holdWarmActive = hold;
    if (hold) {
        holdWarmStartTime = millis();
        // Warte auf Frameende, bevor GPIO gesetzt wird
        uint32_t start = millis();
        while (inFrame && millis() - start < 500) delay(1);
        digitalWrite(btnWarmPin, HIGH);  // Taste halten: HIGH
        if (debugEnabled) Serial.println("[Hold] WARM gehalten (HIGH)");
    } else {
        digitalWrite(btnWarmPin, LOW);   // Taste loslassen: LOW
        if (debugEnabled) Serial.println("[Hold] WARM losgelassen (LOW)");
    }
}

void BalboaVL260_Interface::holdCool(bool hold) {
    if (hold == holdCoolActive) return;  // Keine Änderung
    holdCoolActive = hold;
    if (hold) {
        holdCoolStartTime = millis();
        uint32_t start = millis();
        while (inFrame && millis() - start < 500) delay(1);
        digitalWrite(btnCoolPin, HIGH);  // Taste halten: HIGH
        if (debugEnabled) Serial.println("[Hold] COOL gehalten (HIGH)");
    } else {
        digitalWrite(btnCoolPin, LOW);   // Taste loslassen: LOW
        if (debugEnabled) Serial.println("[Hold] COOL losgelassen (LOW)");
    }
}

/* ============ Modus-Umschaltung ============ */
/* Mode change sequence: Press Warm, then Light within 1 second */
/* Modes cycle: Eco -> Sleep -> Standard -> Eco */

void BalboaVL260_Interface::changeMode() {
    // Check if warm button was already pressed within timeout window
    if (modeChangeWarmPressed && (millis() - modeChangeStartTime < 1000)) {
        // Warm was pressed, now press Light to change mode
        pressLight();
        modeChangeWarmPressed = false;
        
        if (debugEnabled) {
            Serial.println("[ModeChange] Warm+Light sequence completed - mode advancing");
        }
        return;
    }
    
    // Warm button not yet pressed - initiate sequence
    if (!modeChangeWarmPressed) {
        pressWarm();
        modeChangeWarmPressed = true;
        modeChangeStartTime = millis();
        
        if (debugEnabled) {
            Serial.println("[ModeChange] Warm button pressed - waiting for Light");
        }
        return;
    }
    
    // Timeout reached - reset and start over
    if (millis() - modeChangeStartTime >= 1000) {
        modeChangeWarmPressed = false;
        if (debugEnabled) {
            Serial.println("[ModeChange] Timeout - sequence reset");
        }
    }
}

/* ============ Modus-Steuerung ============ */

void BalboaVL260_Interface::nextSpaMode() {
    // FSD FB-004: 150ms Cool press → 300ms delay → Light press
    if (debugEnabled) Serial.println("[Mode] nextSpaMode: COOL(150ms) + delay(300ms) + LIGHT");
    pressButton(btnCoolPin, 150);
    delay(300);
    pressLight();
}

bool BalboaVL260_Interface::setSpaMode(SpaMode target) {
    if (state.spaMode == MODE_UNKNOWN) {
        if (debugEnabled) Serial.println("[setSpaMode] Fehler: Spa-Modus unbekannt");
        return false;
    }
    
    if (state.spaMode == target) {
        if (debugEnabled) Serial.println("[setSpaMode] Bereits im Ziel-Modus");
        return true;
    }
    
    // Calculate steps needed based on cycle: ECO -> SLEEP -> STANDARD -> ECO
    int stepsNeeded = 0;
    SpaMode current = state.spaMode;
    
    // Find shortest path in the cycle
    if (current == MODE_ECO) {
        if (target == MODE_SLEEP) stepsNeeded = 1;
        else if (target == MODE_STANDARD) stepsNeeded = 2;
    }
    else if (current == MODE_SLEEP) {
        if (target == MODE_STANDARD) stepsNeeded = 1;
        else if (target == MODE_ECO) stepsNeeded = 2;
    }
    else if (current == MODE_STANDARD) {
        if (target == MODE_ECO) stepsNeeded = 1;
        else if (target == MODE_SLEEP) stepsNeeded = 2;
    }
    
    if (debugEnabled) {
        Serial.println("[setSpaMode] " + modeToString(current) + " -> " + modeToString(target) + 
                       " (" + String(stepsNeeded) + " Schritte)");
    }
    
    // Send the required number of mode change commands
    // CRITICAL: We cannot verify the mode change in blocking code because
    // main loop() needs to run to process incoming frames and update state.spaMode
    // Solution: Send commands optimistically and rely on frame callbacks for confirmation
    // FSD FB-005: 1200ms minimum between mode cycle attempts
    for (int i = 0; i < stepsNeeded; i++) {
        nextSpaMode();
        if (i < stepsNeeded - 1) delay(1200);  // Wait between cycles (not after last)
    }
    
    // Return optimistic success - actual mode will be confirmed via frame callbacks
    // The UI will update automatically when the next display frame is received
    return true;
}

/* Convenience methods for mode setting */
bool BalboaVL260_Interface::setEco() {
    if (debugEnabled) Serial.println("[Mode] Setze ECO Modus...");
    return setSpaMode(MODE_ECO);
}

bool BalboaVL260_Interface::setStandard() {
    if (debugEnabled) Serial.println("[Mode] Setze STANDARD Modus...");
    return setSpaMode(MODE_STANDARD);
}

bool BalboaVL260_Interface::setSleep() {
    if (debugEnabled) Serial.println("[Mode] Setze SLEEP Modus...");
    return setSpaMode(MODE_SLEEP);
}

void BalboaVL260_Interface::queryCurrentMode() {
    if (modeQueryPending) return;  // Already running
    modeBeforeQuery = state.spaMode;
    modeQueryPending = true;
    modeQueryStartTime = millis();
    nextSpaMode();  // Cycle forward once → spa shows the NEW mode on display
    if (debugEnabled) Serial.println("[Mode] queryCurrentMode: Mode-Taste gedrückt, warte auf Display...");
}

/* ============ Priority 1: Frame Validation ============ */

bool BalboaVL260_Interface::validateFrame(uint32_t frameData) {
    // Extract packet 1 (top 7 bits from 24-bit frame)
    // Note: our buffer has 24 bits, need to reconstruct the frame value
    uint32_t frame_value = 0;
    for (int i = 0; i < 24; i++) {
        frame_value = (frame_value << 1) | buffer[i];
    }
    
    uint8_t p1 = (frame_value >> 17) & 0x7F;
    uint8_t p4 = frame_value & 0x7;
    
    // Checksum validation: p1 bits 6,3,1,0 must be LOW
    if ((p1 & CHECKSUM_MASK) != CHECKSUM_VAL) {
        if (debugEnabled) {
            Serial.printf(
                "DEBUG: Frame failed checksum. p1=0x%02X (masked=0x%02X, expected=0x%02X)\n",
                p1, (p1 & CHECKSUM_MASK), CHECKSUM_VAL
            );
        }
        return false;
    }
    
    // Status checksum: p4 LSB must be LOW (0)
    if ((p4 & 0x1) != 0) {
        if (debugEnabled) {
            Serial.printf(
                "DEBUG: Frame failed p4 LSB check. p4=0x%X (LSB=%d)\n",
                p4, (p4 & 0x1)
            );
        }
        return false;
    }
    
    return true;
}

/* ============ Priority 2: Stability Filtering ============ */

bool BalboaVL260_Interface::updateStability(int16_t candidate, int16_t& lastCandidate, uint8_t& stability) {
    if (candidate == lastCandidate) {
        if (stability < 255) stability++;
    } else {
        lastCandidate = candidate;
        stability = 1;
    }
    
    bool is_stable = (stability >= STABLE_THRESHOLD);
    return is_stable;
}

/* ============ Priority 3: Heater Hysteresis ============ */

void BalboaVL260_Interface::updateHeaterHysteresis(bool heaterBit) {
    if (heaterBit) {
        // Heater bit is HIGH - turn on immediately
        state.heater = true;
        heaterLastState = true;
        heaterOffStartTime = 0;
    } else {
        // Heater bit is LOW
        if (heaterLastState) {
            // Heater was ON, now seeing OFF bit
            if (heaterOffStartTime == 0) {
                heaterOffStartTime = millis();
                // Keep reporting as ON for now (within timeout window)
            } else {
                uint32_t offDuration = millis() - heaterOffStartTime;
                if (offDuration >= HEATER_OFF_TIMEOUT_MS) {
                    // Confirmed OFF after timeout
                    state.heater = false;
                    heaterLastState = false;
                    heaterOffStartTime = 0;
                }
                // else: still in timeout window, keep reporting as ON
            }
        }
        // else: was already OFF, stay OFF
    }
}

/* ============ Getter ============ */

float BalboaVL260_Interface::getTemperature() const {
    return state.lastTemperature;
}

float BalboaVL260_Interface::getTargetTemperature() {
    // If not already reading target temperature, initiate read
    if (!readingTargetTemp) {
        readingTargetTemp = true;
        targetTempReadStartTime = millis();
        // Press the warm button to enter target temperature read mode
        pressWarm();
        if (debugEnabled) {
            Serial.println("[TempRead] Initiated - pressing warm button");
        }
        return state.targetTemperature;
    }
    
    // Wait up to 500ms for display to update with target temperature
    if (millis() - targetTempReadStartTime < 500) {
        // Check if display shows a valid temperature (2 digits only)
        if (state.temperatureValid) {
            // We got the target temperature (displayed after warm press)
            state.targetTemperature = state.lastTemperature;
            readingTargetTemp = false;
            if (debugEnabled) {
                Serial.println("[TempRead] Success - got " + String(state.targetTemperature));
            }
        }
        return state.targetTemperature;
    }
    
    // Timeout - reset reading flag
    readingTargetTemp = false;
    if (debugEnabled) {
        Serial.println("[TempRead] Timeout - no valid temperature received");
    }
    return state.targetTemperature;
}

String BalboaVL260_Interface::getDisplayText() const {
    return state.displayText;
}

String BalboaVL260_Interface::getStatusMessage() const {
    return state.statusMessage;
}

String BalboaVL260_Interface::getStatusMeaning() const {
    return state.statusMeaning;
}

SpaMode BalboaVL260_Interface::getSpaMode() const {
    return state.spaMode;
}

bool BalboaVL260_Interface::isInSetMode() const {
    return state.inSetMode;}

bool BalboaVL260_Interface::jetsOn() const { return state.jets; }
bool BalboaVL260_Interface::lightOn() const { return state.light; }
bool BalboaVL260_Interface::heaterOn() const { return state.heater; }

/* ============ Manual Temperature Management ============ */

int BalboaVL260_Interface::getManualTargetTemperature() const {
    return state.manualTargetTemp;
}

void BalboaVL260_Interface::setManualTargetTemperature(int temp) {
    // Clamp to valid range (26-40°C)
    if (temp < 26) temp = 26;
    if (temp > 40) temp = 40;
    
    if (state.manualTargetTemp != temp) {
        state.manualTargetTemp = temp;
        targetTempInitialized = true;
        if (debugEnabled) {
            Serial.println("[ManualTemp] Zieltemperatur gesetzt: " + String(temp) + "°C");
        }
        // Trigger callback
        if (manualTargetTempChangedCallback) {
            manualTargetTempChangedCallback(temp);
        }
    }
}

bool BalboaVL260_Interface::increaseTargetTemp() {
    if (state.manualTargetTemp >= 40) {
        return false;  // Already at max
    }
    setManualTargetTemperature(state.manualTargetTemp + 1);
    return true;
}

bool BalboaVL260_Interface::decreaseTargetTemp() {
    if (state.manualTargetTemp <= 26) {
        return false;  // Already at min
    }
    setManualTargetTemperature(state.manualTargetTemp - 1);
    return true;
}

bool BalboaVL260_Interface::isTemperatureFromSpa() const {
    return state.temperatureFromSpa;
}

/* ============ Utility Methods ============ */

String BalboaVL260_Interface::modeToString() const {
    return modeToString(state.spaMode);
}

String BalboaVL260_Interface::modeToString(SpaMode mode) {
    switch(mode) {
        case MODE_ECO: return "ECO";
        case MODE_STANDARD: return "STANDARD";
        case MODE_SLEEP: return "SLEEP";
        default: return "";
    }
}

/* ============ Change Detection Callbacks ============ */

void BalboaVL260_Interface::onLightStateChanged(BinaryStateCallback callback) {
    lightChangedCallback = callback;
}

void BalboaVL260_Interface::onJetsStateChanged(BinaryStateCallback callback) {
    jetsChangedCallback = callback;
}

void BalboaVL260_Interface::onHeaterStateChanged(BinaryStateCallback callback) {
    heaterChangedCallback = callback;
}

void BalboaVL260_Interface::onTemperatureChanged(TemperatureCallback callback) {
    tempChangedCallback = callback;
}

void BalboaVL260_Interface::onStatusMessageChanged(StringCallback callback) {
    statusChangedCallback = callback;
}

void BalboaVL260_Interface::onDisplayTextChanged(StringCallback callback) {
    displayTextChangedCallback = callback;
}

void BalboaVL260_Interface::onModeChanged(std::function<void(SpaMode)> callback) {
    modeChangedCallback = callback;
}

void BalboaVL260_Interface::onManualTargetTempChanged(std::function<void(int)> callback) {
    manualTargetTempChangedCallback = callback;
}

void BalboaVL260_Interface::invokeCallback(BinaryStateCallback& cb, bool newValue) {
    if (cb) {
        cb(newValue);
    }
}

void BalboaVL260_Interface::invokeCallback(TemperatureCallback& cb, float newValue) {
    if (cb) {
        cb(newValue);
    }
}

void BalboaVL260_Interface::invokeCallback(StringCallback& cb, const String& newValue) {
    if (cb) {
        cb(newValue);
    }
}

void BalboaVL260_Interface::checkAndPublishChanges() {
    uint32_t now = millis();
    
    // Only publish if minimum interval has passed
    if (now - lastMQTTPublishTime < MQTT_PUBLISH_INTERVAL_MS) {
        return;
    }

    // Check light state change
    if (state.light != lastPublishedLight) {
        invokeCallback(lightChangedCallback, state.light);
        if (mqttEnabled) publishLightState();
        lastPublishedLight = state.light;
    }

    // Check jets state change
    if (state.jets != lastPublishedJets) {
        invokeCallback(jetsChangedCallback, state.jets);
        if (mqttEnabled) publishJetsState();
        lastPublishedJets = state.jets;
    }

    // Check heater state change
    if (state.heater != lastPublishedHeater) {
        invokeCallback(heaterChangedCallback, state.heater);
        if (mqttEnabled) publishHeaterState();
        lastPublishedHeater = state.heater;
    }

    // Check temperature change (never during target-temp adjustment)
    if (!inSetModeDetected && abs(state.lastTemperature - lastPublishedTemp) > 0.1f) {
        invokeCallback(tempChangedCallback, state.lastTemperature);
        if (mqttEnabled) publishTemperature();
        lastPublishedTemp = state.lastTemperature;
    }

    // Check status message change
    if (state.statusMessage != lastPublishedStatus) {
        invokeCallback(statusChangedCallback, state.statusMessage);
        if (mqttEnabled) publishStatusMessage();
        lastPublishedStatus = state.statusMessage;
    }

    // Check display text change
    if (state.displayText != lastPublishedDisplayText) {
        // On 7-segment displays '5' and 'S' share the same segments (0x5B).
        // decode7Seg() returns '5', but when followed by a non-digit the intended
        // character is 'S' (e.g. "5L"→"SL" for SLEEP, "5t"→"St" for STANDARD).
        String dispHuman = state.displayText;
        if (dispHuman.length() >= 2 && dispHuman[0] == '5' && !isDigit(dispHuman[1]))
            dispHuman[0] = 'S';
        invokeCallback(displayTextChangedCallback, dispHuman);
        lastPublishedDisplayText = state.displayText;
    }

    // Check mode change
    if (state.spaMode != lastPublishedMode) {
        if (modeChangedCallback) {
            modeChangedCallback(state.spaMode);
        }
        lastPublishedMode = state.spaMode;
    }

    lastMQTTPublishTime = now;
}

/* ============ MQTT Publishing Framework ============ */

void BalboaVL260_Interface::enableMQTT(const char* brokerIP, uint16_t port) {
    mqttEnabled = true;
    mqttBroker = brokerIP;
    mqttPort = port;
    if (debugEnabled) {
        Serial.println("[MQTT] Enabled - Broker: " + String(brokerIP) + ":" + String(port));
    }
}

void BalboaVL260_Interface::disableMQTT() {
    mqttEnabled = false;
    if (debugEnabled) {
        Serial.println("[MQTT] Disabled");
    }
}

bool BalboaVL260_Interface::isMQTTConnected() const {
    // TODO: Implement actual MQTT client connection check
    // For now, return enabled state as placeholder
    return mqttEnabled;
}

void BalboaVL260_Interface::publishToMQTT(const String& topic, const String& value) {
    if (!mqttEnabled || mqttBroker.isEmpty()) {
        if (debugEnabled) {
            Serial.println("[MQTT] Publish skipped - not configured");
        }
        return;
    }

    // TODO: Implement actual MQTT client publish
    // This is a placeholder that logs the publish intent
    if (debugEnabled) {
        Serial.println("[MQTT] Would publish: " + mqttTopicPrefix + topic + " = " + value);
    }
}

void BalboaVL260_Interface::publishLightState() {
    publishToMQTT("light", state.light ? "on" : "off");
}

void BalboaVL260_Interface::publishJetsState() {
    publishToMQTT("jets", state.jets ? "on" : "off");
}

void BalboaVL260_Interface::publishHeaterState() {
    publishToMQTT("heater", state.heater ? "on" : "off");
}

void BalboaVL260_Interface::publishTemperature() {
    publishToMQTT("temperature", String(state.lastTemperature));
}

void BalboaVL260_Interface::publishStatusMessage() {
    publishToMQTT("status", state.statusMessage);
}

void BalboaVL260_Interface::publishAllStates() {
    publishLightState();
    publishJetsState();
    publishHeaterState();
    publishTemperature();
    publishStatusMessage();
}