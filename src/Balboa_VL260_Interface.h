#ifndef BALBOA_VL260_INTERFACE_H
#define BALBOA_VL260_INTERFACE_H

#include <Arduino.h>
#include <functional>
#include <cmath>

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
    
    // Manual temperature management (when spa not connected)
    int manualTargetTemp;      // Default 26°C, Range 26-40°C
    bool temperatureFromSpa;   // true wenn Temperatur von Spa-Datenleitung empfangen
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
    
    /* --- Manual Temperature Management (when spa not connected) --- */
    int getManualTargetTemperature() const;        // Get manually set target (26-40°C)
    void setManualTargetTemperature(int temp);     // Set target (clamped 26-40°C)
    bool increaseTargetTemp();                     // +1°C, returns false if max reached
    bool decreaseTargetTemp();                     // -1°C, returns false if min reached
    bool isTemperatureFromSpa() const;             // true wenn vom Spa empfangen
    
    /* --- Utility Methods --- */
    String modeToString() const;                   // Convert current mode to String
    static String modeToString(SpaMode mode);      // Convert any mode to String

    // Trigger one mode-key press to make the spa display the current mode briefly.
    // The mode is then read from the next frame automatically via detectSpaMode().
    // After reading, the mode is immediately cycled back to the original.
    // Safe to call at startup when mode is unknown.
    void queryCurrentMode();

    /* --- Change Detection Callbacks (Phase 12) --- */
    typedef std::function<void(bool)> BinaryStateCallback;
    typedef std::function<void(float)> TemperatureCallback;
    typedef std::function<void(const String&)> StringCallback;

    // Register callbacks for state changes
    void onLightStateChanged(BinaryStateCallback callback);
    void onJetsStateChanged(BinaryStateCallback callback);
    void onHeaterStateChanged(BinaryStateCallback callback);
    void onTemperatureChanged(TemperatureCallback callback);
    void onStatusMessageChanged(StringCallback callback);
    void onDisplayTextChanged(StringCallback callback);
    void onModeChanged(std::function<void(SpaMode)> callback);
    void onManualTargetTempChanged(std::function<void(int)> callback);  // NEW: Manual temp changed

    /* --- MQTT Publishing Framework (Phase 12) --- */
    // Enable/disable automatic MQTT publishing
    void enableMQTT(const char* brokerIP, uint16_t port = 1883);
    void disableMQTT();
    bool isMQTTConnected() const;
    
    // Manual publish methods
    void publishLightState();
    void publishJetsState();
    void publishHeaterState();
    void publishTemperature();
    void publishStatusMessage();
    void publishAllStates();

    /* --- Steuerung --- */
    void pressWarm();
    void pressCool();
    void pressLight();
    void pressJets();

    // Long-press / Hold: Hält den GPIO-Pin HIGH bis holdXxx(false) oder Timeout
    void holdWarm(bool hold);   // Warm-Taste halten (kontinuierliche Temp.-Erhöhung)
    void holdCool(bool hold);   // Cool-Taste halten (kontinuierliche Temp.-Absenkung)

    void changeMode();         // Change spa mode: Warm then Light button
    void nextSpaMode();
    bool setSpaMode(SpaMode target);
    
    // Convenience methods for setting specific modes
    bool setEco();             // Set mode to ECO
    bool setStandard();        // Set mode to STANDARD
    bool setSleep();           // Set mode to SLEEP

private:
    /* Callbacks for state changes */
    BinaryStateCallback lightChangedCallback = nullptr;
    BinaryStateCallback jetsChangedCallback = nullptr;
    BinaryStateCallback heaterChangedCallback = nullptr;
    TemperatureCallback tempChangedCallback = nullptr;
    StringCallback statusChangedCallback = nullptr;
    StringCallback displayTextChangedCallback = nullptr;
    std::function<void(SpaMode)> modeChangedCallback = nullptr;
    std::function<void(int)> manualTargetTempChangedCallback = nullptr;  // NEW

    /* MQTT Configuration */
    bool mqttEnabled = false;
    String mqttBroker = "";
    uint16_t mqttPort = 1883;
    String mqttTopicPrefix = "spa/";
    
    /* Last published states (for change detection) */
    bool lastPublishedLight = false;
    bool lastPublishedJets = false;
    bool lastPublishedHeater = false;
    float lastPublishedTemp = -999.0f;
    String lastPublishedStatus = "";
    String lastPublishedDisplayText = "";
    SpaMode lastPublishedMode = MODE_UNKNOWN;
    uint32_t lastMQTTPublishTime = 0;
    static constexpr uint32_t MQTT_PUBLISH_INTERVAL_MS = 100;   // Min interval between publishes (low = fast HW→UI sync)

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
    volatile uint32_t isrPulseCount = 0;  // Diagnostics: counts every CLK pulse
    uint32_t lastPulseDiagTime = 0;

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
    bool justSawBlank = false;      // true for the single frame after a blank frame
    bool targetTempInitialized = false;
    uint32_t lastZeroSeenTime = 0;
    int16_t setTempCandidate = -1;
    static constexpr uint32_t SET_MODE_TIMEOUT_MS = 2000;  // Exit set mode if no 0x00 for 2s

    // queryCurrentMode() state machine
    bool modeQueryPending = false;       // true after queryCurrentMode() called
    SpaMode modeBeforeQuery = MODE_UNKNOWN;  // Mode before we cycled it
    uint32_t modeQueryStartTime = 0;    // When we sent the first press

    // Passive mode detection: if only temperature shown for PASSIVE_STD_TIMEOUT_MS → STANDARD
    uint32_t lastModeTextSeenTime = 0;       // millis() when last mode text (Ec/SL/St) was seen
    bool passiveModeInferred = false;        // true once STANDARD was inferred by elimination
    static constexpr uint32_t PASSIVE_STD_TIMEOUT_MS = 30000;  // 30s of only-temp → STANDARD

    // Temperature staleness: reset temperatureFromSpa if no temp frame for a while
    uint32_t lastStableTempTime = 0;
    static constexpr uint32_t TEMP_STALE_TIMEOUT_MS = 15000;  // 15s ohne Temp → stale
    uint16_t consecutiveTempFrames = 0;  // Zähler für aufeinanderfolgende Temp-Frames
    static constexpr uint16_t TEMP_TRUST_THRESHOLD = 10;  // 10 stabile Temp-Frames bevor tempFromSpa=true
    
    // Hold state (long-press for WARM/COOL)
    // Idle:  GPIO OUTPUT LOW  (Optokoppler aus  → PCB sieht GND = Taste nicht gedrückt)
    // Press: GPIO OUTPUT HIGH (Optokoppler an   → PCB sieht 5V = Taste gedrückt)
    bool holdWarmActive = false;
    bool holdCoolActive = false;
    uint32_t holdWarmStartTime = 0;
    uint32_t holdCoolStartTime = 0;
    static constexpr uint32_t BUTTON_HOLD_TIMEOUT_MS = 10000;  // 10s Sicherheits-Auto-Release
    
    // Mode change tracking (Warm then Light sequence)
    bool modeChangeWarmPressed = false;
    uint32_t modeChangeStartTime = 0;
    
    /* Internal helper methods for change detection */
    void checkAndPublishChanges();
    void invokeCallback(BinaryStateCallback& cb, bool newValue);
    void invokeCallback(TemperatureCallback& cb, float newValue);
    void invokeCallback(StringCallback& cb, const String& newValue);
    void publishToMQTT(const String& topic, const String& value);
};

#endif
