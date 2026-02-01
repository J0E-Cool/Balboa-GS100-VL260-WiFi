# WiFi Konfiguration

## Schritt 1: WiFi-Anmeldedaten eingeben

**Neuer Prozess (Empfohlen):**

1. Flashe die Firmware auf den ESP8266
2. Bei erstem Boot erstellt der ESP einen AP: `Balboa-Setup`
3. Verbinde dich mit diesem AP
4. Öffne im Browser: `http://192.168.4.1`
5. Wähle dein WiFi-Netzwerk
6. Gebe dein WiFi-Passwort ein
7. Bestätige die Konfiguration
8. ESP verbindet sich automatisch
9. WebDashboard ist verfügbar unter der angezeigte IP-Adresse

**Vorteile:**
- ✅ Keine Passwörter im Code
- ✅ Einfacher Setup ohne Editing
- ✅ Passwörter verschlüsselt im ESP gespeichert
- ✅ Keine Exposition im Repository

## Schritt 2: Verbindung überprüfen

Öffne die Serial Monitor (115200 Baud):
```
[WiFiProvisioning] Starting WiFi provisioning system...
[WiFiProvisioning] ✓ Connected to WiFi!
[WiFiProvisioning] SSID: YourNetworkName
[WiFiProvisioning] IP: 192.168.x.x
```

## Schritt 3: WebDashboard testen

Öffne in deinem Browser:
```
http://192.168.x.x/api/status
```

Erwartete Antwort:
```json
{
  "temperature": 0.0,
  "heater": false,
  "jets": false,
  "light": false,
  "status": "",
  "mode": "ECO"
}
```

## Optional: WiFi zurücksetzen

Um die WiFi-Konfiguration zu ändern, sende über Serial Monitor:
```
WIFI_RESET
```

Der ESP wird neu gestartet und zeigt wieder die `Balboa-Setup` AP.

## MQTT Konfiguration

MQTT ist standardmäßig **deaktiviert**. Um es zu aktivieren:

1. Editiere `src/config.h` Zeile 31:
```cpp
#define MQTT_ENABLED 1      // Set to 1 to enable MQTT
```

2. Konfiguriere MQTT-Host:
```cpp
#define MQTT_HOST           "homeassistant.local"  // oder deine MQTT-IP
```

3. Recompile und upload

**Hinweis:** MQTT-Passwörter sollten nicht im Code hardcodiert sein. Ein zukünftiges Update wird MQTT-Credential-Provisioning unterstützen.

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
