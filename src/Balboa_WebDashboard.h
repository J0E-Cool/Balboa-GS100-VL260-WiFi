/*
 * Balboa Web Dashboard (Simplified)
 * Provides REST API and simple status page via HTTP
 * No complex JavaScript to avoid compilation issues
 */

#ifndef BALBOA_WEB_DASHBOARD_H
#define BALBOA_WEB_DASHBOARD_H

#include <Arduino.h>
#include <ESP8266WebServer.h>

class Balboa_MQTT;  // Forward declaration

class BalboaWebDashboard {
public:
    BalboaWebDashboard(uint16_t port = 80);
    
    void begin();
    void loop();
    void stop();
    
    // Link to MQTT client for config management
    void setMqttClient(Balboa_MQTT* mqtt) { mqttClient = mqtt; }
    
    // Update current state
    void setTemperature(float temp) { currentTemp = temp; }
    void setTargetTemperature(float temp) { targetTemp = temp; }
    void setHeater(bool state) { heater = state; }
    void setJets(bool state) { jets = state; }
    void setLight(bool state) { light = state; }
    void setStatusMessage(const String& status) { statusMessage = status; }
    void setMode(const String& mode) { spaMode = mode; }
    void setTempFromSpa(bool valid) { tempFromSpa = valid; }
    void setHwDisplay(const String& text) { hwDisplay = text; }
    
    // Get status as JSON
    String getStatusJSON() const;
    
    // Button callbacks
    typedef std::function<void(const String&)> ButtonCallback;
    void onButtonPress(ButtonCallback callback) { buttonCallback = callback; }
    
    // Start/Stop
    bool isRunning() { return running; }
    
private:
    ESP8266WebServer server;
    bool running = false;
    ButtonCallback buttonCallback = nullptr;
    Balboa_MQTT* mqttClient = nullptr;
    
    // Current state
    float currentTemp = 0.0f;
    float targetTemp = 0.0f;
    bool heater = false;
    bool jets = false;
    bool light = false;
    bool tempFromSpa = false;  // true wenn Temperatur von Spa empfangen
    String statusMessage = "";
    String spaMode = "ECO";
    String hwDisplay = "";
    
    // HTTP handlers
    void handleRoot();
    void handleStatus();
    void handleNotFound();
    void handleButtonPress(const String& button);
    void handleMqttConfig();
    void handleMqttConfigSave();
    void handleMqttConfigPage();
};

#endif // BALBOA_WEB_DASHBOARD_H
