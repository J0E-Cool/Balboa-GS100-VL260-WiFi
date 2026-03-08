#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include "Balboa_VL260_Interface.h"
#include "config.h"

// Spa interface with pins: clk, data, btnWarm, btnCool, btnLight, btnJets, debug
BalboaVL260_Interface spa(PIN_CLOCK, PIN_DISPLAY, PIN_BTN_WARM, PIN_BTN_COOL, PIN_BTN_LIGHT, PIN_BTN_JETS, true);
ESP8266WebServer server(80);

void setup() {
    Serial.begin(115200);

    WiFi.begin(WIFI_SSID, WIFI_PASS);
    while (WiFi.status() != WL_CONNECTED) delay(500);

    spa.begin();

    server.on("/", []() {
        String html = "<h1>Spa Status</h1>";

        if (spa.getTemperature() >= 0)
            html += "<p>Temperatur: " + String(spa.getTemperature()) + " °C</p>";

        String txt = spa.getDisplayText();
        if (txt.length() > 0)
            html += "<p>Anzeige: " + txt + "</p>";

        html += "<p>Jets: " + String(spa.jetsOn() ? "AN" : "AUS") + "</p>";
        html += "<p>Licht: " + String(spa.lightOn() ? "AN" : "AUS") + "</p>";
        html += "<p>Heizung: " + String(spa.heaterOn() ? "AN" : "AUS") + "</p>";

        html += "<a href='/jets'>Jets</a><br>";
        html += "<a href='/light'>Light</a><br>";
        html += "<a href='/mode'>Mode</a><br>";

        server.send(200, "text/html", html);
    });

    server.on("/jets", [](){ spa.pressJets(); server.send(200,"text/plain","OK"); });
    server.on("/light",[](){ spa.pressLight(); server.send(200,"text/plain","OK"); });
    server.on("/mode", [](){ spa.nextSpaMode(); server.send(200,"text/plain","OK"); });

    server.begin();
}

void loop() {
    spa.loop();
    server.handleClient();
}
