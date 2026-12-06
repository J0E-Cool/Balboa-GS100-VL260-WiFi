#ifndef BALBOA_MQTT_H
#define BALBOA_MQTT_H

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include <LittleFS.h>
#include <functional>

struct MqttConfig {
    String broker;
    uint16_t port = 1883;
    String user;
    String pass;
    bool configured = false;
};

class Balboa_MQTT {
public:
    Balboa_MQTT();

    // Initialize (load config from LittleFS, connect if configured)
    void begin();
    void loop();

    // Config management (via WebUI)
    bool saveConfig(const String& broker, uint16_t port,
                    const String& user = "", const String& pass = "");
    bool loadConfig();
    void clearConfig();
    const MqttConfig& getConfig() const { return config; }

    // Publish state updates (call these from spa callbacks)
    void publishTemperature(float temp);
    void publishTargetTemperature(int temp);
    void publishHeater(bool on);
    void publishJets(bool on);
    void publishLight(bool on);
    void publishMode(const String& mode);
    void publishDisplay(const String& text);
    void publishStatus(const String& status);
    void publishTempFromSpa(bool valid);

    // Command callbacks (HA → ESP)
    typedef std::function<void(const String&)> CommandCallback;
    void onCommand(CommandCallback cb) { commandCallback = cb; }

    bool isConnected() const;
    int getState() const;  // PubSubClient state code (-4..-1, 0=OK, 1..5=error)

private:
    WiFiClient wifiClient;
    PubSubClient mqtt;
    MqttConfig config;
    CommandCallback commandCallback = nullptr;

    uint32_t lastReconnectAttempt = 0;
    bool discoveryPublished = false;

    static constexpr uint32_t RECONNECT_INTERVAL_MS = 5000;
    static constexpr const char* CONFIG_FILE = "/mqtt_config.json";

    // Topics
    static constexpr const char* PREFIX = "homeassistant";
    static constexpr const char* NODE_ID = "balboa_spa";

    void connectToBroker();
    void reconnect();
    void publishDiscovery();
    void publishDiscoveryEntity(const char* component, const char* objectId,
                                const char* name, const char* jsonExtra);
    static void mqttCallback(char* topic, byte* payload, unsigned int length);
    static Balboa_MQTT* instance;
};

#endif
