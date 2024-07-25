#include "Balboa_GS100_Interface.h"

byte BalboaVL100_Interface::clockPin;
byte BalboaVL100_Interface::displayPin;
byte BalboaVL100_Interface::buttonPinWarm;
byte BalboaVL100_Interface::buttonPinCool;
byte BalboaVL100_Interface::buttonPinJets;
byte BalboaVL100_Interface::buttonPinLight;
float BalboaVL100_Interface::waterTemperature;                 // current Water temperature
float BalboaVL100_Interface::targetTemperature;                // The wanted target temperature
bool BalboaVL100_Interface::displayDataBufferOverflow;
bool BalboaVL100_Interface::writeTempUp;
bool BalboaVL100_Interface::writeTempDown;
bool BalboaVL100_Interface::writeLight;
bool BalboaVL100_Interface::writeJets;
bool BalboaVL100_Interface::inChangeMode;
bool BalboaVL100_Interface::changeSpaSettings;
unsigned long BalboaVL100_Interface::clockInterruptTime;
int BalboaVL100_Interface::clockBitCounter;
byte BalboaVL100_Interface::displayDataBuffer[displayDataBits];
byte BalboaVL100_Interface::dataIndex;
bool BalboaVL100_Interface::displayDataBufferReady;

//Globals 
bool BalboaVL100_Interface::debug;    // If true activate debug values to write to serial port

// BalboaVL100_Interface::BalboaVL100_Interface(byte setClockPin, byte setReadPin, byte setButtonWarmPin, byte setButtonLightPin, byte setButtonJetsPin, byte setButtonCoolPin)
// {
//       clockPin = setClockPin;
//       displayPin = setReadPin;
//       buttonPinWarm = setButtonWarmPin;
//       buttonPinLight = setButtonLightPin;
//       buttonPinJets = setButtonJetsPin;
//       buttonPinCool = setButtonCoolPin;
//       debug = false;
// }

BalboaVL100_Interface::BalboaVL100_Interface(byte setClockPin, byte setReadPin, byte setButtonWarmPin, byte setButtonLightPin, byte setButtonJetsPin, byte setButtonCoolPin, bool setDebug)
{
      clockPin = setClockPin;
      displayPin = setReadPin;
      buttonPinWarm = setButtonWarmPin;
      buttonPinLight = setButtonLightPin;
      buttonPinJets = setButtonJetsPin;
      buttonPinCool = setButtonCoolPin;
      debug = setDebug;
}

void BalboaVL100_Interface::begin()
{
      pinMode(clockPin, INPUT);
      pinMode(displayPin, INPUT);
      pinMode(buttonPinWarm, OUTPUT);
      digitalWrite(buttonPinWarm, LOW);
      pinMode(buttonPinLight, OUTPUT);
      digitalWrite(buttonPinLight, LOW);
      pinMode(buttonPinJets, OUTPUT);
      digitalWrite(buttonPinJets, LOW);
      pinMode(buttonPinCool, OUTPUT);
      digitalWrite(buttonPinCool, LOW);

      //attachInterrupt(clockPin, clockPinInterrupt, CHANGE);
      attachInterrupt(clockPin, clockPinInterrupt, RISING);
      inChangeMode = false;
}

void BalboaVL100_Interface::stop()
{

      detachInterrupt(digitalPinToInterrupt(clockPin));
}

bool BalboaVL100_Interface::loop()
{
      // if (debug) {
      //    Serial.print(".");
      // }
      if (displayDataBufferReady)
      {
            // Decode data onces available
            decodeDisplayData();

            // Get setTemperature if not known
            if (targetTemperature == 0)
            {
                  writeTempUp = true;
            }

            // Update temperature
            if (updateTempButtonPresses > 0)
            {

                  if (millis() - buttonPressTimerPrevMillis > buttonPressTimerMillis)
                  {

                        buttonPressTimerPrevMillis = millis();

                        if (updateTempDirection == 1)
                        {
                              writeTempDown = true;
                        }
                        else if (updateTempDirection == 2)
                        {
                              writeTempUp = true;
                        }

                        updateTempButtonPresses--;
                  }
            }
      }
      // if (debug) {
      //    Serial.println("Left Balboa loop!");
      // }
      return true;
}

float BalboaVL100_Interface::getTargetTemperature()
{
    writeTempUp = true;
    updateTempButtonPresses = 1;
    //attachInterrupt(clockPin, clockPinInterrupt, CHANGE);
    return targetTemperature;
}

float BalboaVL100_Interface::getTemperature()
{
    return waterTemperature;
    //return 38.0;
};

// byte BalboaVL100_Interface::getDisplayDataBuffer()
// {
//     return displayDataBuffer;
// };

void BalboaVL100_Interface::setTemperature(float Temperature)
{
      float newTargetTemperature = Temperature;
      float updateTempDifference = newTargetTemperature - targetTemperature;

      if (updateTempDifference < 0)
      {
            updateTempDirection = 1;
      } // Temp down
      else if (updateTempDifference > 0)
      {
            updateTempDirection = 2;
      } // Temp up
      else if (updateTempDifference == 0)
      {
            updateTempDirection = 0;
      } // no change

      updateTempButtonPresses = 1 + (abs(updateTempDifference)); // calculate how many times the "button" should be pressed
                                                                     // every button press = 0.5 and the first is to enter the menu
                                                                     //has to be adopted to 1.0 degree step!!!
}

void BalboaVL100_Interface::switchLight()
{
    ;
};

void BalboaVL100_Interface::switchJets()
{
;
};

void BalboaVL100_Interface::changeMode()
{
;
};

void BalboaVL100_Interface::readData()
{
      ;
};

String BalboaVL100_Interface::getStateOfClockPin(){
      return String(digitalRead(clockPin));
}

String BalboaVL100_Interface::getStateOfDisplayPin(){
      return String(digitalRead(displayPin));
}

String BalboaVL100_Interface::getStateOfWarmButtonPin(){
      return String(digitalRead(buttonPinWarm));
}

void BalboaVL100_Interface::decodeDisplayData()
{

      LCD_segment_1 = 0;
      LCD_segment_2 = 0;
      LCD_segment_3 = 0;

      LCD_display = "";
      if (debug) {
         Serial.println("Entered decodeDisplayData(), LCD_display: empty");
      }
      for (int x = 0; x <= displayDataBits; x++)
      {

            if (x <= 6)
            {
                  LCD_segment_1 <<= 1;
                  if (displayDataBuffer[x] == 1)
                  {
                        LCD_segment_1 |= 1;
                  }
                  else
                        LCD_segment_1 |= 0;
            }
            else if (x > 6 && x <= 13)
            {
                  LCD_segment_2 <<= 1;
                  if (displayDataBuffer[x] == 1)
                  {
                        LCD_segment_2 |= 1;
                  }
                  else
                        LCD_segment_2 |= 0;
            }
            else if (x > 13 && x <= 20)
            {
                  LCD_segment_3 <<= 1;
                  if (displayDataBuffer[x] == 1)
                  {
                        LCD_segment_3 |= 1;
                  }
                  else
                        LCD_segment_3 |= 0;
            }
            else if (x == 21)
            {
                  if (displayDataBuffer[x] == 1)
                  {
                        displayJets = true;
                  }
                  else
                        displayJets = false;
            }
            else if (x == 22)
            {
                  if (displayDataBuffer[x] == 1)
                  {
                        displayLight = true;
                  }
                  else
                        displayLight = false;
            }
            else if (x == 23)
            {
                  if (displayDataBuffer[x] == 1)
                  {
                        displayHeater = true;
                  }
                  else
                        displayHeater = false;
            }
      }

      LCD_display_1 = lockup_LCD_character(LCD_segment_1);
      LCD_display_2 = lockup_LCD_character(LCD_segment_2);
      LCD_display_3 = lockup_LCD_character(LCD_segment_3);
      if (debug) {
         Serial.println("LCD_display_1: " + String(LCD_display_1));
         Serial.println("LCD_display_2: " + String(LCD_display_2));
         Serial.println("LCD_display_3: " + String(LCD_display_3));
      }
      // check if temperature or something else is shown on LCD display

      // Number is shown
      if (LCD_segment_1 == 0)
      {
            float Temperature = (10 * LCD_display_2.toInt() + LCD_display_3.toInt() );
            // LCD_display = LCD_display_1 + LCD_display_2 + LCD_display_3;
            waterTemperature = Temperature;
      }

      // Text is shown
      else
      {
            LCD_display = LCD_display_1 + LCD_display_2 + LCD_display_3;
            // float Temperature = (10 * LCD_display_2.toInt() + LCD_display_3.toInt() );

           // if (displayButton)
           // {
           //       setTemperature = Temperature;
           // }
           // else
           // {
           //       waterTemperature = Temperature;
           // }

            LCD_display = LCD_display_2 + LCD_display_3;
      }
      if (debug) {
         Serial.println("LCD_display: " + String(LCD_display));
         Serial.println("Leave decodeDisplayData()");
      }
      displayDataBufferReady = false;
      attachInterrupt(clockPin, clockPinInterrupt, CHANGE);
}


ICACHE_RAM_ATTR void BalboaVL100_Interface::clockPinInterrupt()
{
      // The clock signal changed LOW->HIGH or HIGH->LOW
      //hier wird alles gelesen und/oder geschrieben
      if (debug) {
         Serial.print("*");
      }
      if (!displayDataBufferReady)  // check if display data is already read into the buffer
      {
            // Display Buffer is not complete filled
            if ((micros() - clockInterruptTime) >= durationNewCycle)
            { // New cycle detected
                  //dataIndex = 0;  // reset index of data buffer, not needed, just use clockBitCounter
                  clockBitCounter = 0;  // reset clock counter
                  displayDataBufferReady = false; // set buffer ready flag to false
            }

            clockInterruptTime = micros();

            if (digitalRead(clockPin) == LOW) // clock signal is LOW
            {
                 // hier muss evtl alle output pins auf LOW gesetzt werden? anschauen!
                 // digitalWrite(buttonPin, LOW);
                 // bis jetzt habe ich hierfür noch keine sinnvolle Aktivität identifiziert
            }

            if (digitalRead(clockPin) == HIGH) // clock signal is HIGH
            {
                  // Read display data
                  if (clockBitCounter < displayDataBits) // fill Data Buffer
                  {
                        displayDataBuffer[clockBitCounter] = digitalRead(displayPin);
                        //dataIndex++;
                  }
                  else if (clockBitCounter == displayDataBits)
                  { // Total cycle has passed
                        displayDataBufferReady = true;
                        detachInterrupt(digitalPinToInterrupt(clockPin));
                  }
                  else if (clockBitCounter > displayDataBits)
                  {
                        // not used, at the moment
                        displayDataBufferOverflow = true;
                  }
                  // Write button data if requested
                  // hier muss die komplette Logik für den GS100 rein
                  /*
                  if (writeDisplayData == true && clockBitCounter <= totalDataBits)
                  {
                        if (writeMode)          { digitalWrite(sendPin, LOW); }
                        else if (writeTempUp)   { digitalWrite(buttonPinWarm, HIGH); }
                        else if (writeTempDown) { digitalWrite(buttonPinCool, HIGH);
                              }
                              else if (writeLight)
                              {
                                    digitalWrite(sendPin, LOW);
                              }
                              else if (writePump1)
                              {
                                    digitalWrite(buttonPin, HIGH);
                              }
                              else if (writePump2)
                              {
                                    digitalWrite(buttonPin, LOW);
                              }
                              else if (writePump3)
                              {
                                    digitalWrite(buttonPin, HIGH);
                              }
                              */
                        /*
                        if (clockBitCounter == 39)
                        {

                              if (writeMode)
                              {
                                    digitalWrite(buttonPin, LOW);
                              }
                              else if (writeTempUp)
                              {
                                    digitalWrite(buttonPin, HIGH);
                              }
                              else if (writeTempDown)
                              {
                                    digitalWrite(buttonPin, HIGH);
                              }
                              else if (writeLight)
                              {
                                    digitalWrite(buttonPin, LOW);
                              }
                              else if (writePump1)
                              {
                                    digitalWrite(buttonPin, HIGH);
                              }
                              else if (writePump2)
                              {
                                    digitalWrite(buttonPin, LOW);
                              }
                              else if (writePump3)
                              {
                                    digitalWrite(buttonPin, HIGH);
                              }
                        }

                        else if (clockBitCounter == 40)
                        {

                              if (writeMode)
                              {
                                    digitalWrite(buttonPin, LOW);
                              }
                              else if (writeTempUp)
                              {
                                    digitalWrite(buttonPin, LOW);
                              }
                              else if (writeTempDown)
                              {
                                    digitalWrite(buttonPin, LOW);
                              }
                              else if (writeLight)
                              {
                                    digitalWrite(buttonPin, HIGH);
                              }
                              else if (writePump1)
                              {
                                    digitalWrite(buttonPin, HIGH);
                              }
                              else if (writePump2)
                              {
                                    digitalWrite(buttonPin, HIGH);
                              }
                              else if (writePump3)
                              {
                                    digitalWrite(buttonPin, HIGH);
                              }
                        }

                        else if (clockBitCounter == 41)
                        {

                              if (writeMode)
                              {
                                    digitalWrite(buttonPin, HIGH);
                              }
                              else if (writeTempUp)
                              {
                                    digitalWrite(buttonPin, LOW);
                              }
                              else if (writeTempDown)
                              {
                                    digitalWrite(buttonPin, HIGH);
                              }
                              else if (writeLight)
                              {
                                    digitalWrite(buttonPin, HIGH);
                              }
                              else if (writePump1)
                              {
                                    digitalWrite(buttonPin, LOW);
                              }
                              else if (writePump2)
                              {
                                    digitalWrite(buttonPin, LOW);
                              }
                              else if (writePump3)
                              {
                                    digitalWrite(buttonPin, HIGH);
                              }

                              writeMode = false;
                              writeTempUp = false;
                              writeTempDown = false;
                              writeLight = false;
                              writePump1 = false;
                              writePump2 = false;
                              writePump3 = false;
                        }
                  }
                  */

                  clockBitCounter++;
            }
      }
}

String BalboaVL100_Interface::lockup_LCD_character(int LCD_character)
{

      switch (LCD_character)
      {
          case B0000000: return " ";  break;
          case B1111110: return "0";  break;
          case B0110000: return "1";  break;
          case B1101101: return "2";  break;
          case B1111001: return "3";  break;
          case B0110011: return "4";  break;
          case B1011011: return "5";  break;
          case B1011111: return "6";  break;
          case B1110000: return "7";  break;
          case B1111111: return "8";  break;
          case B1110011: return "9";  break;
          case B1110111: return "A";  break;
       // case B0011111: return "B";  break;
          case B1001110: return "C";  break;
       // case B0111101: return "D";  break;
          case B1001111: return "E";  break;
       //   case B1000111: return "F";  break;
          case B1011110: return "G";  break;
          case B0110111: return "H";  break;
       //   case B0000110: return "I";  break;
          case B0111100: return "J";  break;
       // case B1010111: return "K";  break;
          case B0001110: return "L";  break;
          case B1010100: return "M";  break;
          case B1110110: return "N";  break;
       //   case B1111110: return "O";  break;
          case B1100111: return "P";  break;
          case B1101011: return "Q";  break;
          case B1100110: return "R";  break;
       //   case B1011011: return "S";  break;
       // case B0001111: return "T";  break;
          case B0111110: return "U";  break;
       // case B0111110: return "V";  break;
          case B0101010: return "W";  break;
       // case B0110111: return "X";  break;
       // case B0111011: return "Y";  break;
       // case B1101101: return "Z";  break;
          case B1111101: return "a";  break;
          case B0011111: return "b";  break;
          case B0001101: return "c";  break; 
          case B0111101: return "d";  break;
          case B1101111: return "e";  break;
          case B1000111: return "f";  break;
       // case B1111011: return "g";  break;
          case B0010111: return "h";  break;
          case B0000100: return "i";  break;
          case B0000001: return "j";  break;
          case B1010111: return "k";  break;
          case B0000110: return "l";  break;
          case B0010100: return "m";  break;
          case B0010101: return "n";  break;
          case B0011101: return "o";  break;
        //  case B1100111: return "p";  break;
	  //  case B1110011: return "q";  break;
          case B0000101: return "r";  break;
       // case B1011011: return "s";  break;
          case B0001111: return "t";  break;
          case B0011100: return "u";  break;
       // case B0011100: return "v";  break;
       // case B0010100: return "w";  break;
       // case B0110111: return "x";  break;
          case B0111011: return "y";  break;
          default:       return "-";  break; // Error condition, displays vertical bars
      }
}
