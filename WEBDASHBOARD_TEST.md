# WebDashboard Testanleitung

## Schritt 1: ESP IP-Adresse ermitteln

Verbinde dich mit dem Serial Monitor:

```bash
cd /home/markus/maker-sachen/whirlpool/Balboa-GS100
platformio device monitor
```

**Erwartete Ausgabe beim Boot:**
```
[System] Initializing...
[WiFi] Connecting to YOUR_SSID...
[WiFi] Connected! IP: 192.168.x.x
[WiFi] Signal Strength: -XX dBm
[WebDashboard] HTTP Server started on port 80
```

**Notiere die IP-Adresse** (z.B. `192.168.1.100`)

## Schritt 2: WebDashboard im Browser öffnen

Navigiere zu:
```
http://192.168.x.x/
```

Oder wenn mDNS funktioniert:
```
http://balboa_esp8266.local/
```

## Schritt 3: Erwarteter Inhalt

### Dashboard-Anzeige:
- **Wassertemperatur:** Aktuelle Temperatur in °C
- **Zieltemperatur:** Eingestellte Temperatur
- **Spa-Modus:** ECO, STANDARD, oder SLEEP
- **Status-Indikatoren:**
  - Licht: ON/OFF
  - Jets: Running/Stopped
  - Heater: Active/Inactive

### Steuerschalter (Buttons):
- **Warm** - Temperatur erhöhen
- **Cool** - Temperatur senken
- **Light** - Licht umschalten
- **Jets** - Pumpe umschalten

## Schritt 4: Buttons testen

1. Klicke auf **"Light"** Button
   - Sollte im Dashboard `Light: ON` anzeigen
   - Sollte auf Spa-Display das Licht einschalten
   - Klicke nochmal: `Light: OFF`

2. Klicke auf **"Jets"** Button
   - Sollte im Dashboard `Jets: Running` anzeigen
   - Sollte auf Spa-Display die Pumpe starten
   - Klicke nochmal: `Jets: Stopped`

3. Klicke auf **"Warm"** Button (mehrfach)
   - Sollte im Dashboard `Target: XX°C` erhöhen
   - Sollte auf Spa-Display die Zieltemperatur erhöhen

4. Klicke auf **"Cool"** Button (mehrfach)
   - Sollte im Dashboard `Target: XX°C` senken
   - Sollte auf Spa-Display die Zieltemperatur senken

## Schritt 5: API Endpoints testen

Mit `curl` oder Browser direct die API testen:

```bash
# Status abrufen (JSON)
curl http://192.168.x.x/api/status

# Licht einschalten
curl -X POST http://192.168.x.x/api/button/light

# Jets einschalten
curl -X POST http://192.168.x.x/api/button/jets

# Warm (Temperatur +1)
curl -X POST http://192.168.x.x/api/button/warm

# Cool (Temperatur -1)
curl -X POST http://192.168.x.x/api/button/cool
```

**Erwartete Antwort (JSON):**
```json
{
  "temperature": 38.5,
  "target": 38,
  "mode": "STANDARD",
  "light": true,
  "jets": false,
  "heater": false,
  "status": "OK",
  "timestamp": "2026-02-01T16:46:10"
}
```

## Schritt 6: Echtzeit-Updates testen

1. Öffne Dashboard in zwei Browser-Tabs
2. Klicke in einem Tab einen Button (z.B. Light)
3. Das andere Tab sollte automatisch aktualisieren
4. Updates sollten <1 Sekunde dauern

## Schritt 7: Mobile Test

Öffne Dashboard auf Handy:
```
http://192.168.x.x/
```

- Dashboard sollte responsive sein (angepasst für kleinen Screen)
- Buttons sollten auf Handy-Größe klickbar sein
- Keine Scroll-Fehler

## Troubleshooting

### Dashboard lädt nicht
1. **Prüfe IP-Adresse:** Ist sie korrekt in der URL?
2. **Prüfe Verbindung:** Kann du `ping 192.168.x.x` ausführen?
3. **ESP reboot:** Trenne Strom, warte 5 Sekunden, wieder anschließen
4. **Browser-Cache:** Ctrl+Shift+R (Force Refresh ohne Cache)
5. **Firewall:** Prüfe ob Port 80 nicht blockiert ist

### Buttons funktionieren nicht
1. **Serial Monitor:** Prüfe ob Fehler angezeigt werden
2. **Spa-Verbindung:** Ist ESP noch mit Balboa verbunden?
3. **GPIO Pins:** Sind konfiguriert in `config.h`?
4. **Button Timing:** Jede 500ms min. zwischen Klicks

### Echtzeit-Updates funktionieren nicht
1. Prüfe Browser-Konsole (F12) auf Fehler
2. Check ob API antwortet: `curl http://192.168.x.x/api/status`
3. WiFi-Signal schwach? (Serial Monitor zeigt RSSI)

### MQTT Updates fehlen
1. Prüfe ob MQTT_ENABLED = 1 in config.h
2. Prüfe MQTT Broker erreichbar: `ping mqtt-ip`
3. Prüfe MQTT Topics in Home Assistant (z.B. via Mosquitto)

## Dashboard-Fehlerbehebung

Falls HTML/CSS nicht korrekt lädt:

1. **Seite in einem anderen Browser öffnen**
2. **Cache löschen:** Browser-Einstellungen → Browserdaten löschen
3. **Responsive Mode deaktivieren:** F12 → ESC (DevTools ausblenden)
4. **JavaScript versuchen in Console:**
   ```javascript
   fetch('/api/status').then(r => r.json()).then(console.log)
   ```

## Performance-Messung

Öffne Browser DevTools (F12) → Network Tab:

- **GET / (HTML):** Sollte <200ms sein
- **GET /api/status (JSON):** Sollte <100ms sein
- **Refresh-Intervall:** ~1 Sekunde
- **Gesamtgröße:** HTML <5KB, JSON <500 bytes

## Nach erfolgreichem Test

Wenn alles funktioniert: 
- Dashboard zeigt Echtzeit-Status ✓
- Buttons steuern Spa ✓
- API funktioniert ✓
- Mobile responsive ✓

**Nächste Schritte:**
1. Home Assistant Integration (optional)
2. MQTT Publishing testen
3. 24-Stunden Zuverlässigkeitstest
4. WiFi-Resilience testen
