/*
 * Balboa WiFi Integration Module
 * 
 * Handles WiFi connection, MQTT publishing, and HTTP API
 */

#ifndef BALBOA_WIFI_H
#define BALBOA_WIFI_H

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <PubSubClient.h>

class BalboaWiFi {
public:
    BalboaWiFi();
    
    /**
     * Initialize WiFi and MQTT
     */
    void begin(const char* ssid, const char* password, 
               const char* mqttHost = nullptr, uint16_t mqttPort = 1883);
    
    /**
     * Main WiFi loop - call frequently
     */
    void loop();
    
    /**
     * Check WiFi connection status
     */
    bool isConnected();
    
    /**
     * Get WiFi signal strength (RSSI)
     */
    int getSignalStrength();
    
    /**
     * Check MQTT connection status
     */
    bool isMQTTConnected();
    
    /**
     * Publish temperature to MQTT
     */
    void publishTemperature(float temp);
    
    /**
     * Publish light state to MQTT
     */
    void publishLightState(bool on);
    
    /**
     * Publish jets state to MQTT
     */
    void publishJetsState(bool on);
    
    /**
     * Publish heater state to MQTT
     */
    void publishHeaterState(bool on);
    
    /**
     * Publish spa mode to MQTT
     */
    void publishMode(const String& mode);
    
    /**
     * Publish complete status object
     */
    void publishStatus(const String& jsonStatus);
    
    /**
     * Get connection status as JSON
     */
    String getStatusJSON();
    
private:
    WiFiClient wifiClient;
    PubSubClient mqttClient;
    
    bool wifiConnected = false;
    bool mqttEnabled = false;
    bool mqttConnected = false;
    
    unsigned long lastWiFiCheck = 0;
    unsigned long lastMQTTReconnect = 0;
    unsigned long lastMQTTPublish = 0;
    
    const char* ssid = nullptr;
    const char* password = nullptr;
    const char* mqttHost = nullptr;
    uint16_t mqttPort = 1883;
    
    // MQTT reconnection attempts
    uint8_t mqttReconnectAttempts = 0;
    static const uint8_t MAX_RECONNECT_ATTEMPTS = 5;
    static const unsigned long RECONNECT_DELAY_MS = 5000;
    
    void connectWiFi();
    void disconnectWiFi();
    void reconnectMQTT();
    void handleMQTTMessage(char* topic, byte* payload, unsigned int length);
};

#endif // BALBOA_WIFI_H
