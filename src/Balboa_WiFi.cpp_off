/*
 * Balboa WiFi Implementation
 */

#include "Balboa_WiFi.h"
#include "config.h"

BalboaWiFi::BalboaWiFi() : mqttClient(wifiClient) {
}

void BalboaWiFi::begin(const char* ssid_param, const char* password_param,
                       const char* mqttHost_param, uint16_t mqttPort_param) {
    ssid = ssid_param;
    password = password_param;
    mqttHost = mqttHost_param;
    mqttPort = mqttPort_param;
    
    if (MQTT_ENABLED && mqttHost_param) {
        mqttEnabled = true;
        mqttClient.setServer(mqttHost, mqttPort);
    }
    
    Serial.println("[WiFi] Initializing WiFi connection...");
    WiFi.mode(WIFI_STA);
    WiFi.hostname("balboa-spa");
    connectWiFi();
}

void BalboaWiFi::connectWiFi() {
    if (wifiConnected || ssid == nullptr) {
        return;
    }
    
    Serial.println("[WiFi] Connecting to: " + String(ssid));
    WiFi.begin(ssid, password);
    
    // Wait for connection
    uint32_t timeout = millis() + WIFI_TIMEOUT_MS;
    while (WiFi.status() != WL_CONNECTED && millis() < timeout) {
        delay(100);
        Serial.print(".");
    }
    
    if (WiFi.status() == WL_CONNECTED) {
        wifiConnected = true;
        Serial.println("\n[WiFi] ✓ Connected!");
        Serial.println("[WiFi] IP: " + WiFi.localIP().toString());
        Serial.println("[WiFi] Signal: " + String(WiFi.RSSI()) + " dBm");
        
        if (mqttEnabled) {
            Serial.println("[MQTT] Attempting connection to: " + String(mqttHost));
        }
    } else {
        wifiConnected = false;
        Serial.println("\n[WiFi] ✗ Connection failed");
    }
}

void BalboaWiFi::loop() {
    unsigned long now = millis();
    
    // Check WiFi connection
    if (now - lastWiFiCheck > WIFI_RECONNECT_INTERVAL_MS) {
        lastWiFiCheck = now;
        
        if (WiFi.status() != WL_CONNECTED) {
            if (wifiConnected) {
                Serial.println("[WiFi] Connection lost, reconnecting...");
            }
            wifiConnected = false;
            connectWiFi();
        } else if (!wifiConnected) {
            wifiConnected = true;
            Serial.println("[WiFi] ✓ Reconnected!");
        }
    }
    
    // Check MQTT connection
    #if MQTT_ENABLED
    if (mqttEnabled && wifiConnected) {
        if (!mqttClient.connected()) {
            if (now - lastMQTTReconnect > RECONNECT_DELAY_MS) {
                lastMQTTReconnect = now;
                reconnectMQTT();
            }
        } else {
            mqttClient.loop();
            mqttConnected = true;
        }
    }
    #endif
}

bool BalboaWiFi::isConnected() {
    return wifiConnected && WiFi.status() == WL_CONNECTED;
}

int BalboaWiFi::getSignalStrength() {
    if (isConnected()) {
        return WiFi.RSSI();
    }
    return 0;
}

#if MQTT_ENABLED
bool BalboaWiFi::isMQTTConnected() {
    return mqttEnabled && mqttConnected && mqttClient.connected();
}

void BalboaWiFi::reconnectMQTT() {
    if (!wifiConnected) {
        return;
    }
    
    if (mqttReconnectAttempts >= MAX_RECONNECT_ATTEMPTS) {
        Serial.println("[MQTT] Max reconnection attempts reached");
        return;
    }
    
    Serial.println("[MQTT] Attempting to connect...");
    
    // Attempt connection
    String clientId = "balboa-" + String(ESP.getChipId());
    if (mqttClient.connect(clientId.c_str())) {
        Serial.println("[MQTT] ✓ Connected!");
        mqttConnected = true;
        mqttReconnectAttempts = 0;
        
        // Subscribe to control topics
        mqttClient.subscribe((String(MQTT_TOPIC_PREFIX) + "/+/set").c_str());
    } else {
        mqttConnected = false;
        mqttReconnectAttempts++;
        Serial.println("[MQTT] ✗ Connection failed (attempt " + String(mqttReconnectAttempts) + ")");
    }
}

void BalboaWiFi::publishTemperature(float temp) {
    if (isMQTTConnected()) {
        String payload = String(temp, 1);
        mqttClient.publish(MQTT_TOPIC_TEMP, payload.c_str(), true);
    }
}

void BalboaWiFi::publishLightState(bool on) {
    if (isMQTTConnected()) {
        mqttClient.publish(MQTT_TOPIC_LIGHT, on ? "ON" : "OFF", true);
    }
}

void BalboaWiFi::publishJetsState(bool on) {
    if (isMQTTConnected()) {
        mqttClient.publish(MQTT_TOPIC_JETS, on ? "ON" : "OFF", true);
    }
}

void BalboaWiFi::publishHeaterState(bool on) {
    if (isMQTTConnected()) {
        mqttClient.publish(MQTT_TOPIC_HEATER, on ? "ON" : "OFF", true);
    }
}

void BalboaWiFi::publishMode(const String& mode) {
    if (isMQTTConnected()) {
        mqttClient.publish(MQTT_TOPIC_MODE, mode.c_str(), true);
    }
}

void BalboaWiFi::publishStatus(const String& jsonStatus) {
    if (isMQTTConnected()) {
        mqttClient.publish(MQTT_TOPIC_STATUS, jsonStatus.c_str(), true);
    }
}
#endif

String BalboaWiFi::getStatusJSON() {
    String status = "{";
    status += "\"wifi_connected\":" + String(isConnected() ? 1 : 0) + ",";
    status += "\"wifi_signal\":" + String(getSignalStrength()) + ",";
    status += "\"mqtt_connected\":" + String(isMQTTConnected() ? 1 : 0) + ",";
    status += "\"ip\":\"" + WiFi.localIP().toString() + "\"";
    status += "}";
    return status;
}
