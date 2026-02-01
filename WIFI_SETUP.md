# WiFi & MQTT Konfiguration

## Schritt 1: WiFi-Credentials eintragen

Bearbeite `src/config.h` Zeilen 25-26:

```cpp
#define WIFI_SSID          "YOUR_SSID_HERE"
#define WIFI_PASSWORD      "YOUR_PASSWORD_HERE"
```

**Beispiel für lokales Netzwerk:**
```cpp
#define WIFI_SSID          "MyHomeWiFi"
#define WIFI_PASSWORD      "MySecurePassword123"
```

## Schritt 2: MQTT-Broker konfigurieren (optional)

Zeile 32 in `src/config.h`:

```cpp
#define MQTT_HOST           "homeassistant.local"  // Ändere zu deiner MQTT IP
```

Optionen:
- **Home Assistant mit Standard-Port:** `"homeassistant.local"` oder `"192.168.x.x"`
- **Externer MQTT-Broker:** `"mqtt.example.com"`
- **Lokal (ohne HA):** `"192.168.1.100"` oder `"mqtt.local"`

## Schritt 3: Nach Änderung kompilieren und hochladen

```bash
platformio run --environment d1_mini
platformio run --target upload
```

## Schritt 4: Serial Monitor für WiFi-Status prüfen

```bash
platformio device monitor
```

**Erwartete Ausgabe:**
```
[WiFi] Connecting to MyHomeWiFi...
[WiFi] Connected! IP: 192.168.1.100
[WiFi] Signal Strength: -65 dBm
[MQTT] Connecting to homeassistant.local:1883...
[MQTT] Connected!
```

## Schritt 5: ESP IP-Adresse finden

Serial Monitor zeigt die IP. Oder via:
```bash
ping -r 1 balboa_esp8266.local
```

Oder im Router-DHCP-Status suchen nach "balboa" oder "wemos".

## Schritt 6: WebDashboard testen

Sobald ESP mit WiFi verbunden:
```
http://192.168.1.100/
```

oder wenn mDNS funktioniert:
```
http://balboa_esp8266.local/
```

## Troubleshooting

**WiFi verbindet nicht:**
1. SSID/Passwort doppelt prüfen
2. ESP muss 2.4 GHz WiFi sein (nicht 5 GHz)
3. Serial Monitor liest WiFi-Fehler aus

**MQTT verbindet nicht:**
1. Broker IP prüfen (ping)
2. Prüfe ob MQTT_ENABLED = 1 in config.h
3. Serial Monitor zeigt MQTT-Fehler

**WebDashboard lädt nicht:**
1. Prüfe IP mit Serial Monitor
2. Prüfe ob WebDashboard kompiliert wurde (wurde ggf. deaktiviert)
3. Aktualisiere Seite im Browser (Ctrl+Shift+R für Reload ohne Cache)

## Konfigurierte MQTT-Topics

Nach erfolgreicher Verbindung:

```
spa/temperature      - Aktuelle Wassertemperatur
spa/target_temp      - Zieltemperatur
spa/mode            - ECO, STANDARD oder SLEEP
spa/light           - true/false
spa/jets            - true/false
spa/heater          - true/false
spa/status          - JSON Status der Spa
```

## API Endpoints (Web)

```
GET  http://[ESP_IP]/api/status           - JSON status
POST http://[ESP_IP]/api/button/warm      - Warm button
POST http://[ESP_IP]/api/button/cool      - Cool button
POST http://[ESP_IP]/api/button/light     - Light toggle
POST http://[ESP_IP]/api/button/jets      - Jets toggle
```
