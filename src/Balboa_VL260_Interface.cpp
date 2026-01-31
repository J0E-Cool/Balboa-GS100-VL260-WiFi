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
    state.displayText = "";
    state.jets = false;
    state.light = false;
    state.heater = false;
    state.spaMode = MODE_UNKNOWN;
    state.frameValid = false;
    state.frameStability = 0;

    instance = this;
}

/* ============ Setup ============ */

void BalboaVL260_Interface::begin() {
    pinMode(clkPin, INPUT);
    pinMode(dataPin, INPUT);

    pinMode(btnWarmPin, INPUT);
    pinMode(btnCoolPin, INPUT);
    pinMode(btnLightPin, INPUT);
    pinMode(btnJetsPin, INPUT);

    attachInterrupt(digitalPinToInterrupt(clkPin), clockISR, RISING);
}

/* ============ Loop ============ */

void BalboaVL260_Interface::loop() {
    if (frameReady) {
        decodeFrame();
        frameReady = false;
        attachInterrupt(digitalPinToInterrupt(clkPin), clockISR, RISING);
    }
}

/* ============ ISR ============ */

void IRAM_ATTR BalboaVL260_Interface::clockISR() {
    if (!instance) return;

    instance->inFrame = true;
    uint32_t now = micros();

    if (now - instance->lastClockMicros > FRAME_GAP_US) {
        instance->bitCounter = 0;
    }

    instance->lastClockMicros = now;

    if (instance->bitCounter < DISPLAY_BITS) {
        instance->buffer[instance->bitCounter++] =
            digitalRead(instance->dataPin);
    } else {
        instance->frameReady = true;
        instance->inFrame = false;
        detachInterrupt(digitalPinToInterrupt(instance->clkPin));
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

    // Priority 3: Heater Hysteresis - update before using
    bool heaterBit = (s1 >> 2) & 0x1;
    updateHeaterHysteresis(heaterBit);

    // Extract status bits (but use debounced heater state)
    state.jets   = buffer[21];
    state.light  = buffer[22];
    // state.heater updated via updateHeaterHysteresis()

    char c1 = decode7Seg(s1);
    char c2 = decode7Seg(s2);
    char c3 = decode7Seg(s3);

    String txt = "";
    if (c1 != ' ') txt += c1;
    txt += c2;
    txt += c3;

    state.displayText = txt;

    // Priority 2: Stability Filtering - only publish stable temperatures
    int16_t candidateTemp = -1;
    
    /* Temperatur erkennen */
    if (c1 == ' ' && isDigit(c2) && isDigit(c3)) {
        candidateTemp = (c2 - '0') * 10 + (c3 - '0');
        
        // Update stability and only publish when stable
        if (updateStability(candidateTemp, lastCandidateTemp, tempStability)) {
            state.lastTemperature = candidateTemp;
            state.temperatureValid = true;
        }
    } else {
        state.temperatureValid = false;
    }

    detectSpaMode(txt);

    if (debugEnabled) {
        Serial.printf(
            "Display=%s Temp=%.1f (stability=%d) Jets=%d Light=%d Heater=%d Mode=%d Valid=%d\n",
            txt.c_str(),
            state.lastTemperature,
            tempStability,
            state.jets,
            state.light,
            state.heater,
            state.spaMode,
            state.frameValid ? 1 : 0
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
        case 0b0000100: return 'i';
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
    if (t == "Ec") state.spaMode = MODE_ECO;
    else if (t == "St") state.spaMode = MODE_STANDARD;
    else if (t == "Sl") state.spaMode = MODE_SLEEP;
}

/* ============ Button Handling ============ */

void BalboaVL260_Interface::pressButton(uint8_t pin, uint16_t ms) {
    uint32_t start = millis();
    while (inFrame && millis() - start < 500) delay(1);

    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
    delay(ms);
    pinMode(pin, INPUT);
}

void BalboaVL260_Interface::pressWarm()  { pressButton(btnWarmPin); }
void BalboaVL260_Interface::pressCool()  { pressButton(btnCoolPin); }
void BalboaVL260_Interface::pressLight() { pressButton(btnLightPin); }
void BalboaVL260_Interface::pressJets()  { pressButton(btnJetsPin); }

/* ============ Modus-Steuerung ============ */

void BalboaVL260_Interface::nextSpaMode() {
    pressCool();
    delay(150);
    pressLight();
}

bool BalboaVL260_Interface::setSpaMode(SpaMode target) {
    if (state.spaMode == MODE_UNKNOWN) return false;

    for (int i = 0; i < 3; i++) {
        if (state.spaMode == target) return true;
        nextSpaMode();
        delay(1200);
    }
    return false;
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

String BalboaVL260_Interface::getDisplayText() const {
    return state.displayText;
}

SpaMode BalboaVL260_Interface::getSpaMode() const {
    return state.spaMode;
}

bool BalboaVL260_Interface::jetsOn() const { return state.jets; }
bool BalboaVL260_Interface::lightOn() const { return state.light; }
bool BalboaVL260_Interface::heaterOn() const { return state.heater; }
