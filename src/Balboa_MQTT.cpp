#include "Balboa_MQTT.h"
#include "FirmwareVersion.h"
#include <ArduinoJson.h>

Balboa_MQTT* Balboa_MQTT::instance = nullptr;

Balboa_MQTT::Balboa_MQTT() : mqtt(wifiClient) {
    instance = this;
}

// ============ Config Persistence (LittleFS) ============

void Balboa_MQTT::begin() {
    if (!LittleFS.begin()) {
        Serial.println("[MQTT] LittleFS Mount fehlgeschlagen");
        return;
    }
    if (loadConfig()) {
        connectToBroker();
    } else {
        Serial.println("[MQTT] Keine Konfiguration gespeichert — bitte über WebUI einrichten");
    }
}

bool Balboa_MQTT::loadConfig() {
    if (!LittleFS.exists(CONFIG_FILE)) return false;

    File f = LittleFS.open(CONFIG_FILE, "r");
    if (!f) return false;

    StaticJsonDocument<256> doc;
    if (deserializeJson(doc, f)) {
        f.close();
        return false;
    }
    f.close();

    config.broker = doc["broker"].as<String>();
    config.port = doc["port"] | 1883;
    config.user = doc["user"].as<String>();
    config.pass = doc["pass"].as<String>();
    config.configured = config.broker.length() > 0;

    Serial.println("[MQTT] Config geladen: " + config.broker + ":" + String(config.port));
    return config.configured;
}

bool Balboa_MQTT::saveConfig(const String& broker, uint16_t port,
                              const String& user, const String& pass) {
    StaticJsonDocument<256> doc;
    doc["broker"] = broker;
    doc["port"] = port;
    doc["user"] = user;
    doc["pass"] = pass;

    File f = LittleFS.open(CONFIG_FILE, "w");
    if (!f) {
        Serial.println("[MQTT] Fehler: Kann Config-Datei nicht schreiben");
        return false;
    }
    serializeJson(doc, f);
    f.close();

    config.broker = broker;
    config.port = port;
    config.user = user;
    config.pass = pass;
    config.configured = broker.length() > 0;

    Serial.println("[MQTT] Config gespeichert: " + broker + ":" + String(port));

    // (Re-)connect with new config
    if (config.configured) {
        mqtt.disconnect();
        connectToBroker();
    }
    return true;
}

void Balboa_MQTT::clearConfig() {
    LittleFS.remove(CONFIG_FILE);
    config = MqttConfig();
    mqtt.disconnect();
    Serial.println("[MQTT] Config gelöscht");
}

void Balboa_MQTT::connectToBroker() {
    mqtt.setServer(config.broker.c_str(), config.port);
    mqtt.setCallback(mqttCallback);
    mqtt.setBufferSize(512);
    Serial.println("[MQTT] Verbinde mit " + config.broker + ":" + String(config.port) + "...");
}

void Balboa_MQTT::loop() {
    if (!WiFi.isConnected() || !config.configured) return;

    if (!mqtt.connected()) {
        uint32_t now = millis();
        if (now - lastReconnectAttempt >= RECONNECT_INTERVAL_MS) {
            lastReconnectAttempt = now;
            reconnect();
        }
        return;
    }
    mqtt.loop();
}

bool Balboa_MQTT::isConnected() const {
    return const_cast<PubSubClient&>(mqtt).connected();
}

int Balboa_MQTT::getState() const {
    return const_cast<PubSubClient&>(mqtt).state();
}

void Balboa_MQTT::reconnect() {
    Serial.print("[MQTT] Verbinde mit " + config.broker + "...");

    const String clientId = String(NODE_ID) + "-" + String(ESP.getChipId(), HEX);
    bool ok;
    if (config.user.length() > 0 && config.pass.length() > 0) {
        ok = mqtt.connect(clientId.c_str(), config.user.c_str(), config.pass.c_str(),
                          MQTT_TOPIC_ROOT "/status", 0, true, "offline");
    } else {
        ok = mqtt.connect(clientId.c_str(), MQTT_TOPIC_ROOT "/status", 0, true, "offline");
    }

    if (ok) {
        Serial.println(" verbunden!");
        mqtt.publish(MQTT_TOPIC_ROOT "/status", "online", true);

        // Subscribe to command topics
        mqtt.subscribe(MQTT_TOPIC_ROOT "/cmd/light/set");
        mqtt.subscribe(MQTT_TOPIC_ROOT "/cmd/jets/set");
        mqtt.subscribe(MQTT_TOPIC_ROOT "/cmd/mode/set");
        mqtt.subscribe(MQTT_TOPIC_ROOT "/cmd/target_temp/set");
        commandsEnabledAt = millis() + COMMAND_STARTUP_GRACE_MS;

        // Publish HA auto-discovery (once per connect)
        publishDiscovery();
    } else {
        Serial.println(" fehlgeschlagen (rc=" + String(mqtt.state()) + ")");
    }
}

// ============ HA MQTT Auto-Discovery ============

void Balboa_MQTT::publishDiscovery() {
    Serial.println("[MQTT] Sende Home Assistant Auto-Discovery...");

    // --- Climate entity (main thermostat) ---
    String climateTopic = String(PREFIX) + "/climate/" + NODE_ID + "/config";
    String climatePayload =
        "{"
        "\"name\":\"Whirlpool\","
        "\"unique_id\":\"" MQTT_NODE_ID "_climate\","
        "\"temp_cmd_t\":\"" MQTT_TOPIC_ROOT "/cmd/target_temp/set\","
        "\"temp_stat_t\":\"" MQTT_TOPIC_ROOT "/state/target_temp\","
        "\"curr_temp_t\":\"" MQTT_TOPIC_ROOT "/state/temperature\","
        "\"mode_cmd_t\":\"" MQTT_TOPIC_ROOT "/cmd/mode/set\","
        "\"mode_stat_t\":\"" MQTT_TOPIC_ROOT "/state/mode_ha\","
        "\"modes\":[\"off\",\"heat\"],"
        "\"min_temp\":26,"
        "\"max_temp\":40,"
        "\"temp_step\":1,"
        "\"temp_unit\":\"C\","
        "\"avty_t\":\"" MQTT_TOPIC_ROOT "/status\","
        "\"dev\":{\"ids\":[\"" MQTT_DEVICE_ID "\"],\"name\":\"Balboa GS100 Spa\","
                  "\"mf\":\"Balboa\",\"mdl\":\"GS100/VL260\","
                  "\"sw\":\"" FIRMWARE_VERSION "\"}"
        "}";
    mqtt.publish(climateTopic.c_str(), climatePayload.c_str(), true);

    // --- Light switch ---
    publishDiscoveryEntity("switch", "light", "Spa Licht",
        "\"cmd_t\":\"" MQTT_TOPIC_ROOT "/cmd/light/set\","
        "\"stat_t\":\"" MQTT_TOPIC_ROOT "/state/light\","
        "\"pl_on\":\"ON\",\"pl_off\":\"OFF\","
        "\"icon\":\"mdi:lightbulb\"");

    // --- Jets switch ---
    publishDiscoveryEntity("switch", "jets", "Spa Jets",
        "\"cmd_t\":\"" MQTT_TOPIC_ROOT "/cmd/jets/set\","
        "\"stat_t\":\"" MQTT_TOPIC_ROOT "/state/jets\","
        "\"pl_on\":\"ON\",\"pl_off\":\"OFF\","
        "\"icon\":\"mdi:hot-tub\"");

    // --- Heater binary sensor ---
    publishDiscoveryEntity("binary_sensor", "heater", "Spa Heizung",
        "\"stat_t\":\"" MQTT_TOPIC_ROOT "/state/heater\","
        "\"pl_on\":\"ON\",\"pl_off\":\"OFF\","
        "\"dev_cla\":\"heat\"");

    // --- Mode sensor ---
    publishDiscoveryEntity("sensor", "mode", "Spa Modus",
        "\"stat_t\":\"" MQTT_TOPIC_ROOT "/state/mode\","
        "\"icon\":\"mdi:thermostat\"");

    // --- Display sensor ---
    publishDiscoveryEntity("sensor", "display", "Spa Display",
        "\"stat_t\":\"" MQTT_TOPIC_ROOT "/state/display\","
        "\"icon\":\"mdi:monitor\"");

    // --- Temperature sensor ---
    publishDiscoveryEntity("sensor", "temperature", "Spa Wassertemperatur",
        "\"stat_t\":\"" MQTT_TOPIC_ROOT "/state/temperature\","
        "\"unit_of_meas\":\"°C\","
        "\"dev_cla\":\"temperature\"");

    // --- Mode select ---
    publishDiscoveryEntity("select", "mode_select", "Spa Modus Auswahl",
        "\"cmd_t\":\"" MQTT_TOPIC_ROOT "/cmd/mode/set\","
        "\"stat_t\":\"" MQTT_TOPIC_ROOT "/state/mode\","
        "\"options\":[\"ECO\",\"SLEEP\",\"STANDARD\"],"
        "\"icon\":\"mdi:format-list-bulleted\"");

    Serial.println("[MQTT] Discovery gesendet (" + String(8) + " Entities)");
    discoveryPublished = true;
}

void Balboa_MQTT::publishDiscoveryEntity(const char* component, const char* objectId,
                                          const char* name, const char* jsonExtra) {
    String topic = String(PREFIX) + "/" + component + "/" + NODE_ID + "_" + objectId + "/config";
    String payload =
        "{\"name\":\"" + String(name) + "\","
        "\"unique_id\":\"" + String(MQTT_ENTITY_ID_PREFIX) + String(objectId) + "\","
        + String(jsonExtra) + ","
        "\"avty_t\":\"" MQTT_TOPIC_ROOT "/status\","
        "\"dev\":{\"ids\":[\"" MQTT_DEVICE_ID "\"],\"name\":\"Balboa GS100 Spa\","
                  "\"mf\":\"Balboa\",\"mdl\":\"GS100/VL260\","
                  "\"sw\":\"" FIRMWARE_VERSION "\"}"
        "}";
    mqtt.publish(topic.c_str(), payload.c_str(), true);
}

// ============ Publish State ============

void Balboa_MQTT::publishTemperature(float temp) {
    if (!mqtt.connected()) return;
    mqtt.publish(MQTT_TOPIC_ROOT "/state/temperature", String((int)temp).c_str(), true);
}

void Balboa_MQTT::publishTargetTemperature(int temp) {
    if (!mqtt.connected()) return;
    mqtt.publish(MQTT_TOPIC_ROOT "/state/target_temp", String(temp).c_str(), true);
}

void Balboa_MQTT::publishHeater(bool on) {
    if (!mqtt.connected()) return;
    mqtt.publish(MQTT_TOPIC_ROOT "/state/heater", on ? "ON" : "OFF", true);
}

void Balboa_MQTT::publishJets(bool on) {
    if (!mqtt.connected()) return;
    mqtt.publish(MQTT_TOPIC_ROOT "/state/jets", on ? "ON" : "OFF", true);
}

void Balboa_MQTT::publishLight(bool on) {
    if (!mqtt.connected()) return;
    mqtt.publish(MQTT_TOPIC_ROOT "/state/light", on ? "ON" : "OFF", true);
}

void Balboa_MQTT::publishMode(const String& mode) {
    if (!mqtt.connected()) return;
    mqtt.publish(MQTT_TOPIC_ROOT "/state/mode", mode.c_str(), true);
    // For climate entity: map spa mode to HA climate modes
    // ECO/SLEEP/STANDARD → "heat" (spa is always heating towards target)
    mqtt.publish(MQTT_TOPIC_ROOT "/state/mode_ha", "heat", true);
}

void Balboa_MQTT::publishDisplay(const String& text) {
    if (!mqtt.connected()) return;
    mqtt.publish(MQTT_TOPIC_ROOT "/state/display", text.c_str(), true);
}

void Balboa_MQTT::publishStatus(const String& status) {
    if (!mqtt.connected()) return;
    mqtt.publish(MQTT_TOPIC_ROOT "/state/status_msg", status.c_str(), true);
}

void Balboa_MQTT::publishTempFromSpa(bool valid) {
    if (!mqtt.connected()) return;
    mqtt.publish(MQTT_TOPIC_ROOT "/state/temp_valid", valid ? "true" : "false", true);
}

// ============ Receive Commands ============

void Balboa_MQTT::mqttCallback(char* topic, byte* payload, unsigned int length) {
    if (!instance || !instance->commandCallback) return;

    String t = String(topic);
    String msg;
    msg.reserve(length);
    for (unsigned int i = 0; i < length; i++) {
        msg += (char)payload[i];
    }

    Serial.println("[MQTT] Empfangen: " + t + " = " + msg);

    if ((int32_t)(millis() - instance->commandsEnabledAt) < 0) {
        Serial.println("[MQTT] Kommando während Startschutz ignoriert");
        return;
    }

    if (t == MQTT_TOPIC_ROOT "/cmd/light/set") {
        instance->commandCallback("LIGHT");
    } else if (t == MQTT_TOPIC_ROOT "/cmd/jets/set") {
        instance->commandCallback("JETS");
    } else if (t == MQTT_TOPIC_ROOT "/cmd/mode/set") {
        // ECO, SLEEP, STANDARD → MODE_ECO, MODE_SLEEP, MODE_STANDARD
        msg.toUpperCase();
        instance->commandCallback("MODE_" + msg);
    } else if (t == MQTT_TOPIC_ROOT "/cmd/target_temp/set") {
        instance->commandCallback("TARGET_TEMP:" + msg);
    }
}
