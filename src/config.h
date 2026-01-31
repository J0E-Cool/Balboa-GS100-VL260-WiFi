#pragma once

// =======================
// Hardware Pins
// =======================
#define PIN_CLOCK       D5
#define PIN_DISPLAY     D6

#define PIN_BTN_WARM    D1
#define PIN_BTN_COOL    D2
#define PIN_BTN_JETS    D3
#define PIN_BTN_LIGHT   D4

// =======================
// Display
// =======================
#define DISPLAY_BITS 24

// =======================
// WiFi / MQTT
// =======================
#define WIFI_SSID     "DEIN_WLAN"
#define WIFI_PASS     "DEIN_PASS"

#define MQTT_HOST     "homeassistant.local"
#define MQTT_PORT     1883

// =======================
// Ausgabe-Modus
// true  = Home Assistant (MQTT)
// false = Web UI only
// =======================
#define USE_MQTT true
