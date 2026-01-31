#ifndef BALBOA_VL260_INTERFACE_H
#define BALBOA_VL260_INTERFACE_H

#include <Arduino.h>

/* ================= Konfiguration ================= */

#define DISPLAY_BITS 24
#define FRAME_GAP_US 3000

/* ================= Frame Validation & Stability ================= */
#define CHECKSUM_MASK 0x4B          // Bits 6,3,1,0 must be LOW
#define CHECKSUM_VAL 0x00           // Expected checksum value
#define STABLE_THRESHOLD 3          // Require 3 consecutive identical frames
#define HEATER_OFF_TIMEOUT_MS 500   // Wait 500ms before reporting heater OFF

/* ================= Typen ================= */

enum SpaMode {
    MODE_UNKNOWN,
    MODE_ECO,
    MODE_STANDARD,
    MODE_SLEEP
};

struct VL260_DisplayState {
    float lastTemperature;
    bool temperatureValid;
    
    float targetTemperature;   // Currently set target temperature (updated by getTargetTemperature)

    String displayText;
    String statusMessage;      // Decoded status message (e.g., "HH", "OH", "SA", etc.)
    String statusMeaning;      // Human-readable status meaning

    bool jets;
    bool light;
    bool heater;

    SpaMode spaMode;
    bool inSetMode;            // True if in settings/edit mode (detected by 0x00 in p2/p3)
    
    // New: Frame validation and stability
    bool frameValid;
    uint8_t frameStability;
};

/* ================= Klasse ================= */

class BalboaVL260_Interface {
public:
    BalboaVL260_Interface(
        uint8_t clk,
        uint8_t data,
        uint8_t btnWarm,
        uint8_t btnCool,
        uint8_t btnLight,
        uint8_t btnJets,
        bool debug = false
    );

    void begin();
    void loop();

    /* --- Status --- */
    float getTemperature() const;
    float getTargetTemperature();           // Reads target temp by pressing warm button once
    String getDisplayText() const;
    String getStatusMessage() const;
    String getStatusMeaning() const;
    SpaMode getSpaMode() const;
    bool isInSetMode() const;   // Returns true if currently in set/edit mode

    bool jetsOn() const;
    bool lightOn() const;
    bool heaterOn() const;

    /* --- Steuerung --- */
    void pressWarm();
    void pressCool();
    void pressLight();
    void pressJets();

    void changeMode();         // Change spa mode: Warm then Light button
    void nextSpaMode();
    bool setSpaMode(SpaMode target);

private:
    /* Pins */
    uint8_t clkPin;
    uint8_t dataPin;
    uint8_t btnWarmPin;
    uint8_t btnCoolPin;
    uint8_t btnLightPin;
    uint8_t btnJetsPin;

    /* ISR / Frame */
    static void IRAM_ATTR clockISR();
    static BalboaVL260_Interface* instance;

    volatile bool frameReady;
    volatile bool inFrame;
    volatile uint8_t bitCounter;
    volatile uint32_t lastClockMicros;
    volatile uint8_t buffer[DISPLAY_BITS];

    /* State */
    VL260_DisplayState state;
    bool debugEnabled;

    /* Intern */
    void decodeFrame();
    void pressButton(uint8_t pin, uint16_t ms = 120);

    char decode7Seg(uint8_t bits);
    void detectSpaMode(const String& txt);
    void detectStatusMessage(const String& txt);
    
    // New: Priority 1 improvements
    bool validateFrame(uint32_t frameData);
    bool updateStability(int16_t candidate, int16_t& lastCandidate, uint8_t& stability);
    void updateHeaterHysteresis(bool heaterBit);
    
    // Stability tracking
    int16_t lastCandidateTemp = -1;
    uint8_t tempStability = 0;
    
    // Heater hysteresis tracking
    bool heaterLastState = false;
    uint32_t heaterOffStartTime = 0;
    
    // Target temperature tracking (for getTargetTemperature)
    bool readingTargetTemp = false;
    uint32_t targetTempReadStartTime = 0;
    
    // Set mode tracking (triggered by 0x00 in p2/p3)
    bool inSetModeDetected = false;
    uint32_t lastZeroSeenTime = 0;
    int16_t setTempCandidate = -1;
    static constexpr uint32_t SET_MODE_TIMEOUT_MS = 2000;  // Exit set mode if no 0x00 for 2s
    
    // Mode change tracking (Warm then Light sequence)
    bool modeChangeWarmPressed = false;
    uint32_t modeChangeStartTime = 0;
};

#endif
