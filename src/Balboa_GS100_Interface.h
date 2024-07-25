#ifndef Balboa_GS100_Interface_h
#define Balboa_GS100_Interface_h

#include <Arduino.h>

//const byte displayDataBufferSize           = 26;       // Size of display data buffer
const byte displayDataBits                 = 24;       // 0-24 bits length of display data within a cycle
//const byte buttonDataBits                  = 2;        // 0-2 bits length of button data within a cycle
//const byte totalDataBits                   = 24;       // 0- total number of pulses within a cycle
const unsigned int durationNewCycle        = 5000;     // How many microsecounds to detect new cycle if no interrupt occurs 
const unsigned long buttonPressTimerMillis = 500;      // Timer in milliseconds between update temperature button presses 
const unsigned int delayToLeaveChangeMode  = 3000;     // Delay needed to leave change mode (temperature or mode switch)


class BalboaVL100_Interface {

  public:
    
    BalboaVL100_Interface(byte setClockPin, byte setReadPin, byte setButtonWarmPin, byte setButtonLightPin, byte setButtonJetsPin, byte setButtonCoolPin, bool setDebug);
    
    // Interface control
    void begin();                                 // Initializes the stream output to Serial by default
    bool loop();                                  // Returns true if valid data is available
    void stop();                                  // Disables the clock hardware interrupt 
    void resetStatus();                           // Resets the state of all status components as changed for sketches to get the current status    
    //void updateTemperature(float Temperature);    // Function to set the water temperature
    float getTargetTemperature();                 // Returns Target temperature
	  //void setTargetTemperature(float Temperature); // Function to set the water temperature
    float getTemperature();
    void setTemperature(float Temperature);
    void switchLight();
    void switchJets();
    void changeMode();
    String getStateOfClockPin();
    String getStateOfDisplayPin();
    String getStateOfWarmButtonPin();
   // byte getDisplayDataBuffer();

    // Status tracking
    static float waterTemperature;                 // current Water temperature
    static float targetTemperature;                // The wanted target temperature
    String spaMode;                         // The mode, wich is set sleep/standard/eco
    String LCD_display;                     // The text shown on display
	  int pumpSpeed;                          // speed of pump 0=off ?? 1=speed_1,  2=speed_2
    bool displayButtonWarm;                 // Temp up button pressed
    bool displayButtonCool;                 // Temp down button pressed
    bool displayHeater;                     // Heater running or not
    bool displayJets;                       // Pump running or not 
    bool displayLight;                      // Hot tube lights activated or not
    static bool displayDataBufferOverflow;
    
    // Write button data to control unit  
    //not needed static bool writeDisplayData;                // If something should be written to button data line  
    //static bool writeMode;
    static bool writeTempUp;
    static bool writeTempDown;
    static bool writeLight;
    static bool writeJets;
    static bool changeSpaSettings;  

  private:
    
    static void clockPinInterrupt();
    void decodeDisplayData();
    void readData();
    String lockup_LCD_character(int LCD_character);
    int LCD_segment_1;
    int LCD_segment_2;
    int LCD_segment_3;
    String LCD_display_1;
    String LCD_display_2;
    String LCD_display_3;
    static byte displayDataBuffer[displayDataBits];     // Array of display data measurements 
    static unsigned long clockInterruptTime;
    static int clockBitCounter;                       // Counter of pulses within a cycle
    static byte dataIndex;                                     
    static bool displayDataBufferReady;                    // Is buffer available to be decoded
    static bool inChangeMode;              // True if entered change mode by pressing Warm/Cool button                    
    static byte clockPin;
    static byte displayPin;
    static byte buttonPinWarm;
    static byte buttonPinCool;
    static byte buttonPinJets;
    static byte buttonPinLight;
    static bool debug;
    
    int updateTempDirection;
    int updateTempButtonPresses;
    unsigned long buttonPressTimerPrevMillis; 
};

  
#endif  // Balboa_GS100_Interface_h
