 /*
 *    
 *    Main board: Wemos D1 mini - esp8266
 *  
 *    SPA display controller for Balboa system GS510SZ
 *    
 */

#include <WiFiClient.h>
#ifdef ESP32
#include <WebServer.h>
#include <WiFi.h>
#else
#include <ESP8266WebServer.h>
#include <ESP8266WiFi.h>  
#endif
#include "Balboa_GS100_Interface.h" 
#include <index.h>



#ifdef ESP32
#define setClockPin 1  // CHANGE ME
#define setReadPin  2  // CHANGE ME
#define setWarmButtonPin 5 // CHANGE ME
#define setLightButtonPin 6 // CHANGE ME
#define setJetsButtonPin 7 // CHANGE ME
#define setCoolButtonPin 8 // CHANGE ME 
#else
#define setClockPin D1  
#define setReadPin  D2  
#define setWarmButtonPin D5
#define setLightButtonPin D6
#define setJetsButtonPin D7
#define setCoolButtonPin D8
#endif
#define LED_BUILTIN 2
//#define debug true    // If true activate debug values to write to serial port

//Constants
const char *wifi_ssid                    = "Julias WLAN-Netzwerk";          // WiFi SSID
const char *wifi_pwd                     = "Mvwidas20";          // WiFi Password 
const char *wifi_hostname                = "SPA";

//Globals 
bool debug = true;    // If true activate debug values to write to serial port

char serialMonitorInput       = 0;                  // Serial monitor data
unsigned long printMillis     = 3000;               // Time in milliseconds the status are printed 
unsigned long printPrevMillis = 0;                  // Store previous millis
long output_counter = 0;

// Initialize components
WiFiClient espClient;                                           // Setup WiFi client definition WiFi
BalboaVL100_Interface Balboa(setClockPin, setReadPin, setWarmButtonPin, setLightButtonPin, setJetsButtonPin, setCoolButtonPin, debug);
#ifdef ESP32
WebServer server(80);
#else
ESP8266WebServer server(80);
#endif

/**************************************************************************/
/* Setup WiFi connection                                                  */
/**************************************************************************/

void setup_wifi() {

    /*  WiFi status return values and meaning 
        WL_IDLE_STATUS      = 0,
        WL_NO_SSID_AVAIL    = 1,
        WL_SCAN_COMPLETED   = 2,
        WL_CONNECTED        = 3,
        WL_CONNECT_FAILED   = 4,
        WL_CONNECTION_LOST  = 5,
        WL_WRONG_PASSWORD   = 6,
        WL_DISCONNECTED     = 7 */
  
    if (debug){ Serial.print("WiFi.status(): "); Serial.println(WiFi.status()); }
    
    int WiFi_retry_counter = 0;
    WiFi.mode(WIFI_STA);
    WiFi.hostname(wifi_hostname);
    #ifdef ESP32
    WiFi.setSleep(false);
    #else
    WiFi.setSleepMode(WIFI_NONE_SLEEP);
    #endif
    WiFi.begin(wifi_ssid, wifi_pwd);
    
    // Loop until reconnected or max retry then restart
    while (WiFi.status() != WL_CONNECTED){
        WiFi_retry_counter ++;
        if (WiFi_retry_counter == 30) {ESP.restart();}  
        if (debug){ Serial.print("WiFi.status(): "); Serial.print(WiFi.status()); 
                    Serial.print("   WiFi retry: "); Serial.println(WiFi_retry_counter); } 
        delay(1000);
    }
    
    if (debug){ Serial.print("WiFi connected: ");Serial.println(WiFi.localIP());}

}

// Inhalt der Weibseite generieren
String prepareHtmlPage()
{
  String htmlPage = "Temperatur in &deg;C       :  " + String(Balboa.getTemperature()) + "<br>" +
                    "Target Temperatur in &deg;C:  " + String(Balboa.getTargetTemperature()) + "<br>" +
                    "Display:  " + String(Balboa.LCD_display) ;//+ "<br>" +
                   // "Target Temperatur in &deg;C:  " + String(Balboa.getTargetTemperature()) + "<br>" +
                  //  "Target Temperatur in &deg;C:  " + String(Balboa.getTargetTemperature());//Ausgabe der Temperatur+
            
  return htmlPage;
}

void handleRoot() 
{
 String s = webpage;
 server.send(200, "text/html", s);
}

void setup()
{
  Serial.begin(115200);
  Serial.println();
  setup_wifi();
  if (debug) { Serial.println("Welcome to SPA - Balboa system GS100");}
  Balboa.begin();
/*  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }
  Serial.println(" verbunden");
  server.begin();
  Serial.printf("Webserver gestartet, öffnen Sie %s in einem Webbrowser\n", WiFi.localIP().toString().c_str());
*/
  server.on("/", []() {
    //server.send(200, "text/plain", "Hi! I am ESP8266.");
    server.send(200, "text/html", prepareHtmlPage());
  });
  
  server.begin();
  if (debug) { Serial.println("HTTP server started"); } 
  if (debug) {
    Serial.println("Temperature: " + String(Balboa.getTemperature()));
    Serial.println("Target Temperature: " + String(Balboa.getTargetTemperature()));
    Serial.println("DisplayDataBuffer: " + String(Balboa.displayDataBufferOverflow));
    //Serial.println("Temperatur: " + String(Balboa.getTemperature()));
    //Serial.println("Temperatur: " + String(Balboa.getTemperature()));
  }
}



void loop()
{
  Balboa.loop();
  server.handleClient();
  
  if (debug == true && output_counter == 1000000) {
    Serial.println("Temperature: " + String(Balboa.getTemperature()));
    Serial.println("Target Temperature: " + String(Balboa.getTargetTemperature()));
    Serial.println("DisplayData: " + String(Balboa.LCD_display));
    Serial.println("DisplayPinStat: " + Balboa.getStateOfDisplayPin());    
    Serial.println("ClockPinStat: " + Balboa.getStateOfClockPin());
    Serial.println("ButtonWarmPinStat: " + Balboa.getStateOfWarmButtonPin());
    Serial.println("Counter: " + String(output_counter));
    output_counter = 0;
    //Serial.println("Temperatur: " + String(Balboa.getTemperature()));
    //Serial.println("Temperatur: " + String(Balboa.getTemperature()));
  }
  output_counter ++;
/*
  // warten auf Verbindung vom Client (Webbrowser)
  if (WiFi.status() != WL_CONNECTED){ setup_wifi(); } // Check WiFi connnection reconnect otherwise 

 
      Serial.println("\n[Client hat sich verbunden]");
      
    while (server.client().connected())
    {
      // zeilenweise einlesen was der Client (Webbrowser) anfragt
      if (client.available())
      {
        String line = client.readStringUntil('\r');
        Serial.print(line);
        // bis zum Ende der Anfrage warten (=Leerzeile)
        if (line.length() == 1 && line[0] == '\n')
        {
          client.println(prepareHtmlPage()); // Antwort ausgeben
          break;
        }
      }
    }
    
    delay(1000); // dem Browser Zeit geben um die Antwort zu empfangen
    // Die Verbindung schließen:
    server.client().stop();
    Serial.println("[Client getrennt]");
    Serial.print("C = "); 
    Serial.println(Balboa.getTemperature());
    delay(10);
  }
  */
}