/*
 * Balboa Web Dashboard Implementation
 */

#include "Balboa_WebDashboard.h"

BalboaWebDashboard::BalboaWebDashboard(uint16_t port) : server(port) {
}

void BalboaWebDashboard::begin() {
    server.on("/", [this]() { handleRoot(); });
    server.on("/api/status", [this]() { handleStatus(); });
    server.on("/api/button/warm", [this]() { handleButtonPress("WARM"); });
    server.on("/api/button/cool", [this]() { handleButtonPress("COOL"); });
    server.on("/api/button/light", [this]() { handleButtonPress("LIGHT"); });
    server.on("/api/button/jets", [this]() { handleButtonPress("JETS"); });
    server.onNotFound([this]() { handleNotFound(); });
    
    server.begin();
    running = true;
    Serial.println("[WebDashboard] ✓ Started on port 80");
}

void BalboaWebDashboard::loop() {
    if (running) {
        server.handleClient();
    }
}

void BalboaWebDashboard::stop() {
    server.stop();
    running = false;
}

String BalboaWebDashboard::getStatusJSON() const {
    String json = "{";
    json += "\"temperature\":" + String(currentTemp, 1) + ",";
    json += "\"targetTemperature\":" + String(targetTemp, 1) + ",";
    json += "\"heater\":" + String(heater ? "true" : "false") + ",";
    json += "\"jets\":" + String(jets ? "true" : "false") + ",";
    json += "\"light\":" + String(light ? "true" : "false") + ",";
    json += "\"status\":\"" + statusMessage + "\",";
    json += "\"mode\":\"" + spaMode + "\"";
    json += "}";
    return json;
}

void BalboaWebDashboard::handleRoot() {
    // Simple HTML response - no complex JavaScript to avoid compilation issues
    const char html[] = "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n\r\n"
        "<html><head><title>Balboa Spa</title></head><body>"
        "<h1>Balboa Spa Control</h1>"
        "<p>API Endpoints:</p>"
        "<ul>"
        "<li>GET /api/status - Current status JSON</li>"
        "<li>POST /api/button/warm - Warm button</li>"
        "<li>POST /api/button/cool - Cool button</li>"
        "<li>POST /api/button/light - Light button</li>"
        "<li>POST /api/button/jets - Jets button</li>"
        "</ul>"
        "</body></html>";
    
    server.send(200, "text/html", 
        "<html><head><title>Balboa Spa</title></head><body>"
        "<h1>Balboa Spa Control</h1>"
        "<p>API Endpoints:</p>"
        "<ul>"
        "<li>GET /api/status - Current status JSON</li>"
        "<li>POST /api/button/warm - Warm button</li>"
        "<li>POST /api/button/cool - Cool button</li>"
        "<li>POST /api/button/light - Light button</li>"
        "<li>POST /api/button/jets - Jets button</li>"
        "</ul>"
        "</body></html>");
}

void BalboaWebDashboard::handleStatus() {
    server.send(200, "application/json", getStatusJSON());
}

void BalboaWebDashboard::handleButtonPress(const String& button) {
    server.send(200, "text/plain", "Button " + button + " pressed");
    Serial.println("[WebDashboard] Button pressed: " + button);
}

void BalboaWebDashboard::handleNotFound() {
    server.send(404, "text/plain", "Not Found");
}
