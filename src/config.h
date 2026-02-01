#pragma once

/*
 * WiFi & MQTT Configuration for Balboa ESP8266
 * 
 * ⚠️ SECURITY WARNING:
 * Store WiFi credentials securely. Do not commit to version control.
 * Use environment variables or OTA provisioning in production.
 */

// ============ Hardware Pins ============
#define PIN_CLOCK       D5          // GPIO14 - Display clock input
#define PIN_DISPLAY     D6          // GPIO12 - Display data input

#define PIN_BTN_WARM    D1          // GPIO5  - Warm button output
#define PIN_BTN_COOL    D2          // GPIO4  - Cool button output
#define PIN_BTN_JETS    D3          // GPIO0  - Jets button output
#define PIN_BTN_LIGHT   D4          // GPIO2  - Light button output

// ============ Display Configuration ============
#define DISPLAY_BITS 24

// ============ WiFi Configuration ============
// TODO: Replace with your WiFi SSID and password
#define WIFI_SSID          "Julias WLAN-Netzwerk"
#define WIFI_PASSWORD      "Mvwidas20"
#define WIFI_TIMEOUT_MS    10000
#define WIFI_RECONNECT_INTERVAL_MS 5000

// ============ MQTT Configuration ============
#define MQTT_ENABLED 0      // Set to 0 to disable MQTT
#define USE_MQTT MQTT_ENABLED

#if MQTT_ENABLED
  #define MQTT_HOST           "homeassistant.local"  // Your MQTT broker
  #define MQTT_PORT           1883
  #define MQTT_USER           ""                     // Optional
  #define MQTT_PASS           ""                     // Optional
  
  // MQTT Topic hierarchy (Home Assistant compatible)
  #define MQTT_TOPIC_PREFIX   "home/spa"
  #define MQTT_TOPIC_TEMP     "home/spa/temperature"
  #define MQTT_TOPIC_LIGHT    "home/spa/light"
  #define MQTT_TOPIC_JETS     "home/spa/jets"
  #define MQTT_TOPIC_HEATER   "home/spa/heater"
  #define MQTT_TOPIC_STATUS   "home/spa/status"
  #define MQTT_TOPIC_MODE     "home/spa/mode"
  
  // MQTT publish interval (milliseconds)
  #define MQTT_PUBLISH_INTERVAL_MS 1000
#endif

// ============ Web Server Configuration ============
#define WEB_SERVER_ENABLED 1
#define WEB_SERVER_PORT 80
#define WEB_UPDATE_INTERVAL_MS 500

// ============ System Configuration ============
#define SYSTEM_DEBUG 1
#define SYSTEM_SERIAL_SPEED 115200

// Balboa controller model
#define BALBOA_MODEL "GS100"
#define BALBOA_CONTROLLER_VERSION 38

// ============ Feature Flags ============
#define FEATURE_TEST_MODE 1         // Enable test mode (frame injection)
#define FEATURE_OTA_UPDATE 0        // Enable OTA firmware updates
#define FEATURE_HEATER_CONTROL 0    // Enable remote heater control (disabled for safety)

// ============ Temperature Configuration ============
#define TEMP_MIN_CELSIUS 20
#define TEMP_MAX_CELSIUS 40
#define TEMP_DEFAULT_CELSIUS 38

// ============ State Management ============
#define STATE_PUBLISH_INTERVAL_MS 2000
#define STATE_CHANGE_COOLDOWN_MS 500

// ============ API Endpoints ============
#define API_ENDPOINT_STATUS "/api/spa/status"
#define API_ENDPOINT_TEMP "/api/spa/temperature"
#define API_ENDPOINT_LIGHT "/api/spa/light"
#define API_ENDPOINT_JETS "/api/spa/jets"
