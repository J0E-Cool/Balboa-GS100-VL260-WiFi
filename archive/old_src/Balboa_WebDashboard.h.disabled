#ifndef BALBOA_WEB_DASHBOARD_H
#define BALBOA_WEB_DASHBOARD_H

#include <Arduino.h>
#include <ESP8266WebServer.h>
#include <string>
#include <functional>

/**
 * Balboa Web Test Dashboard
 * Provides browser-based interface for testing frame injection and monitoring
 * Runs on ESP8266 without requiring the actual spa hardware
 */

class BalboaWebDashboard {
public:
    typedef std::function<void(uint32_t)> FrameCallback;
    
    BalboaWebDashboard(uint16_t port = 80);
    
    void begin();
    void loop();
    void stop();
    
    // Register callback for frame injection
    void onFrameInjected(FrameCallback callback);
    
    // Update display values for the dashboard
    void setTemperature(float temp);
    void setTargetTemperature(float temp);
    void setHeater(bool state);
    void setJets(bool state);
    void setLight(bool state);
    void setStatusMessage(const String& status);
    void setMode(const String& mode);
    
private:
    ESP8266WebServer server;
    FrameCallback frameCallback = nullptr;
    
    // Current state for display
    float currentTemp = 0.0f;
    float targetTemp = 0.0f;
    bool heater = false;
    bool jets = false;
    bool light = false;
    String statusMessage = "";
    String spaMode = "ECO";
    
    // Frame injection history
    String injectionHistory = "";
    int historyCount = 0;
    static constexpr int MAX_HISTORY = 20;
    
    // Request handlers
    void handleRoot();
    void handleAPI();
    void handleInjectFrame();
    void handleRunScenario();
    void handleStop();
    void handleNotFound();
    
    // HTML generation
    String generateHTML() const;
    String generateStatusJSON() const;
    
    // Utilities
    void addToHistory(uint32_t frame);
};

#endif
