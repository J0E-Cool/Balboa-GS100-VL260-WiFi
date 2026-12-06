/*
 * Balboa Web Dashboard Implementation
 */

#include "Balboa_WebDashboard.h"
#include "Balboa_MQTT.h"
#include "FirmwareVersion.h"

BalboaWebDashboard::BalboaWebDashboard(uint16_t port) : server(port) {
}

void BalboaWebDashboard::begin() {
    server.on("/", [this]() { handleRoot(); });
    server.on("/api/status", [this]() { handleStatus(); });
    server.on("/api/button/warm",         [this]() { handleButtonPress("WARM"); });
    server.on("/api/button/cool",         [this]() { handleButtonPress("COOL"); });
    server.on("/api/button/warm/hold",    [this]() { handleButtonPress("WARM_HOLD"); });
    server.on("/api/button/warm/release", [this]() { handleButtonPress("WARM_RELEASE"); });
    server.on("/api/button/cool/hold",    [this]() { handleButtonPress("COOL_HOLD"); });
    server.on("/api/button/cool/release", [this]() { handleButtonPress("COOL_RELEASE"); });
    server.on("/api/button/light",        [this]() { handleButtonPress("LIGHT"); });
    server.on("/api/button/jets",         [this]() { handleButtonPress("JETS"); });
    server.on("/api/mode/eco", [this]() { handleButtonPress("MODE_ECO"); });
    server.on("/api/mode/standard", [this]() { handleButtonPress("MODE_STANDARD"); });
    server.on("/api/mode/sleep", [this]() { handleButtonPress("MODE_SLEEP"); });
    server.on("/mqtt", [this]() { handleMqttConfigPage(); });
    server.on("/api/mqtt/config", HTTP_GET, [this]() { handleMqttConfig(); });
    server.on("/api/mqtt/config", HTTP_POST, [this]() { handleMqttConfigSave(); });
    server.onNotFound([this]() { handleNotFound(); });
    
    server.begin();
    running = true;
    Serial.println("[WebDashboard] ✓ Started on port 80");
}

void BalboaWebDashboard::loop() {
    if (running) {
        server.handleClient();
    }
}

void BalboaWebDashboard::stop() {
    server.stop();
    running = false;
}

String BalboaWebDashboard::getStatusJSON() const {
    String json = "{";
    json += "\"firmware\":\"" FIRMWARE_VERSION "\",";
    json += "\"temperature\":" + String((int)currentTemp) + ",";
    json += "\"targetTemperature\":" + String((int)targetTemp) + ",";
    json += "\"tempFromSpa\":" + String(tempFromSpa ? "true" : "false") + ",";
    json += "\"heater\":" + String(heater ? "true" : "false") + ",";
    json += "\"jets\":" + String(jets ? "true" : "false") + ",";
    json += "\"light\":" + String(light ? "true" : "false") + ",";
    json += "\"status\":\"" + statusMessage + "\",";
    json += "\"hwDisplay\":\"" + hwDisplay + "\",";
    json += "\"mode\":\"" + spaMode + "\"";
    json += "}";
    return json;
}

void BalboaWebDashboard::handleRoot() {
    String html = "<!DOCTYPE html><html><head><meta charset='UTF-8'>"
        "<meta name='viewport' content='width=device-width,initial-scale=1'>"
        "<title>Balboa Spa Control</title>"
        "<style>"
        "body{font-family:Arial,sans-serif;background:#1a1a2e;color:#eee;margin:0;padding:20px;text-align:center}"
        ".container{max-width:600px;margin:0 auto;background:#16213e;border-radius:15px;padding:20px;box-shadow:0 4px 20px rgba(0,0,0,0.5)}"
        "h1{color:#0f3460;margin:0 0 20px 0}"
        ".status-box{background:#0f3460;border-radius:10px;padding:15px;margin-bottom:20px}"
        ".disp-row{display:flex;justify-content:center;gap:12px;flex-wrap:wrap;margin-bottom:12px}"
        ".disp-box{background:#0a0a1a;border:1px solid #1a3a5c;border-radius:10px;padding:12px 15px;min-width:110px}"
        ".disp-label{font-size:11px;color:#888;text-transform:uppercase;letter-spacing:1px;margin-bottom:4px}"
        ".disp-val{font-size:40px;font-weight:bold;color:#00d4ff}"
        ".disp-box-hw{border-color:#4a3a00}"
        ".disp-hw-val{font-size:34px;font-weight:bold;color:#ffd700;font-family:monospace;letter-spacing:4px}"
        ".status-item{display:inline-block;margin:10px;padding:8px 15px;border-radius:20px;background:#1a1a2e}"
        ".status-on{background:#00d4ff;color:#000;font-weight:bold}"
        ".buttons{margin:20px 0}"
        ".btn{display:inline-block;width:140px;height:60px;margin:10px;font-size:18px;font-weight:bold;"
        "border:none;border-radius:10px;cursor:pointer;transition:all 0.3s;color:#fff}"
        ".btn:active{transform:scale(0.95)}"
        ".btn-warm{background:linear-gradient(145deg,#e94560,#c23050)}"
        ".btn-cool{background:linear-gradient(145deg,#00d4ff,#0099cc)}"
        ".btn-light{background:linear-gradient(145deg,#ffd700,#ccaa00)}"
        ".btn-jets{background:linear-gradient(145deg,#7b68ee,#5a4db3)}"
        ".btn:hover{opacity:0.8;transform:scale(1.05)}"
        ".btn-mode{display:inline-block;width:120px;height:60px;margin:5px;font-size:16px;font-weight:bold;"
        "border:2px solid #00d4ff;border-radius:8px;cursor:pointer;transition:all 0.3s;color:#00d4ff;background:#16213e;vertical-align:top}"
        ".btn-mode:hover{background:#00d4ff;color:#000;transform:scale(1.05)}"
        ".btn-mode:active{transform:scale(0.95)}"
        ".btn-mode-eco{}"
        ".btn-mode-std{}"
        ".btn-mode-slp{}"
        ".message{margin-top:15px;padding:10px;border-radius:5px;background:#0f3460;color:#00d4ff;font-size:14px}"
        "</style></head><body>"
        "<div class='container'>"
        "<h1>🌊 Balboa Spa Control</h1>"
        "<div style='margin:-12px 0 14px;color:#888;font-size:12px'>Firmware v" FIRMWARE_VERSION "</div>"
        "<div class='status-box'>"
        "<div class='disp-row'>"
        "<div class='disp-box'><div class='disp-label'>Temperatur</div><div class='disp-val' id='temp'>--°C</div></div>"
        "<div class='disp-box'><div class='disp-label'>Ziel</div><div class='disp-val' id='target'>--°C</div></div>"
        "<div class='disp-box disp-box-hw'><div class='disp-label'>Display</div><div class='disp-hw-val' id='hw-display'>--</div></div>"
        "</div>"
        "<div style='font-size:18px;color:#00d4ff;margin-bottom:10px'>Modus: <span id='mode'>--</span></div>"
        "<div style='margin-top:5px'>"
        "<span class='status-item' id='status-heater'>Heizung: OFF</span>"
        "<span class='status-item' id='status-jets'>Jets: OFF</span>"
        "<span class='status-item' id='status-light'>Licht: OFF</span>"
        "</div>"
        "<div class='message' id='status-msg'>Bereit</div>"
        "</div>"
        "<div class='buttons'>"
        "<button class='btn btn-cool' onclick='pressTemp(-1)'>❄️ COOL<br><small>Temp -1°C</small></button>"
        "<button class='btn btn-warm' onclick='pressTemp(+1)'>🔥 WARM<br><small>Temp +1°C</small></button><br>"
        "<button class='btn btn-light' onclick='press(\"light\")'>💡 LIGHT<br><small>Beleuchtung</small></button>"
        "<button class='btn btn-jets' onclick='press(\"jets\")'>🌀 JETS<br><small>Pumpe</small></button>"
        "</div>"
        "<div style='margin-top:20px;border-top:2px solid #0f3460;padding-top:20px'>"
        "<div style='font-size:16px;color:#aaa;margin-bottom:10px'>Modus wählen:</div>"
        "<button class='btn-mode btn-mode-slp' onclick='setMode(\"sleep\")'>😴<br>SLEEP</button>"
        "<button class='btn-mode btn-mode-eco' onclick='setMode(\"eco\")'>🌱<br>ECO</button>"
        "<button class='btn-mode btn-mode-std' onclick='setMode(\"standard\")'>⚡<br>STANDARD</button>"
        "</div>"
        "<div style='margin-top:15px'><a href='/mqtt' style='color:#888;font-size:13px'>⚙️ MQTT Einstellungen</a></div>"
        "</div>"
        "<script>"
        "var targetTemp=26;"
        "function pressTemp(dir){"
        "targetTemp=Math.min(40,Math.max(26,targetTemp+dir));"
        "document.getElementById('target').innerText=targetTemp+'°C';"
        "var btn=dir>0?'warm':'cool';"
        "fetch('/api/button/'+btn,{method:'POST'}).then(function(){updateStatus();}).catch(function(e){console.error(e);});"
        "}"
        "function press(btn){"
        "fetch('/api/button/'+btn,{method:'POST'})"
        ".then(r=>r.text())"
        ".then(d=>{document.getElementById('status-msg').innerText='✓ '+btn.toUpperCase()+' gedrückt';updateStatus();})"
        ".catch(e=>document.getElementById('status-msg').innerText='❌ Fehler: '+e);"
        "}"
        "function setMode(mode){"
        "fetch('/api/mode/'+mode,{method:'POST'})"
        ".then(r=>r.text())"
        ".then(d=>{document.getElementById('status-msg').innerText='✓ Modus '+mode.toUpperCase()+' wird gesetzt...';updateStatus();})"
        ".catch(e=>document.getElementById('status-msg').innerText='❌ Fehler: '+e);"
        "}"        "function updateStatus(){"
        "fetch('/api/status')"
        ".then(r=>r.json())"
        ".then(d=>{"
        "var te=document.getElementById('temp');"
        "if(d.tempFromSpa){te.innerText=parseInt(d.temperature)+'°C';te.style.color='#00d4ff';}"
        "else if(d.temperature>0){te.innerText='~'+parseInt(d.temperature)+'°C';te.style.color='#ff8800';}"
        "else{te.innerText='--°C';te.style.color='#666';}"
        "targetTemp=parseInt(d.targetTemperature);"
        "document.getElementById('target').innerText=targetTemp+'°C';"
        "document.getElementById('hw-display').innerText=d.hwDisplay||'--';"
        "document.getElementById('mode').innerText=(d.mode&&d.mode!='UNBEKANNT')?d.mode:'--';"
        "document.getElementById('status-heater').className='status-item'+(d.heater?' status-on':'');"
        "document.getElementById('status-heater').innerText='Heizung: '+(d.heater?'ON':'OFF');"
        "document.getElementById('status-jets').className='status-item'+(d.jets?' status-on':'');"
        "document.getElementById('status-jets').innerText='Jets: '+(d.jets?'ON':'OFF');"
        "document.getElementById('status-light').className='status-item'+(d.light?' status-on':'');"
        "document.getElementById('status-light').innerText='Licht: '+(d.light?'ON':'OFF');"
        "if(d.status)document.getElementById('status-msg').innerText=d.status;"
        "})"
        ".catch(e=>console.error(e));"
        "}"
        "updateStatus();"
        "setInterval(updateStatus,1000);"
        "</script></body></html>";
    
    server.send(200, "text/html", html);
}

void BalboaWebDashboard::handleStatus() {
    server.send(200, "application/json", getStatusJSON());
}

void BalboaWebDashboard::handleButtonPress(const String& button) {
    server.send(200, "text/plain", "Button " + button + " pressed");
    Serial.println("[WebDashboard] Button pressed: " + button);
    
    // Trigger callback if registered
    if (buttonCallback) {
        buttonCallback(button);
    }
}

void BalboaWebDashboard::handleMqttConfig() {
    if (!mqttClient) {
        server.send(500, "application/json", "{\"error\":\"MQTT not available\"}");
        return;
    }
    const MqttConfig& cfg = mqttClient->getConfig();
    String json = "{";
    json += "\"broker\":\"" + cfg.broker + "\",";
    json += "\"port\":" + String(cfg.port) + ",";
    json += "\"user\":\"" + cfg.user + "\",";
    json += "\"hasPassword\":" + String(cfg.pass.length() > 0 ? "true" : "false") + ",";
    json += "\"configured\":" + String(cfg.configured ? "true" : "false") + ",";
    json += "\"connected\":" + String(mqttClient->isConnected() ? "true" : "false") + ",";
    json += "\"state\":" + String(mqttClient->getState());
    json += "}";
    server.send(200, "application/json", json);
}

void BalboaWebDashboard::handleMqttConfigSave() {
    if (!mqttClient) {
        server.send(500, "application/json", "{\"error\":\"MQTT not available\"}");
        return;
    }
    String broker = server.arg("broker");
    String portStr = server.arg("port");
    String user = server.arg("user");
    String pass = server.arg("pass");

    broker.trim();
    user.trim();
    if (broker.length() == 0) {
        server.send(400, "application/json", "{\"error\":\"Broker IP required\"}");
        return;
    }

    if (broker.startsWith("http://") || broker.startsWith("https://")) {
        server.send(400, "application/json", "{\"error\":\"Enter hostname or IP without http:// or https://\"}");
        return;
    }

    if (broker.startsWith("mqtt://")) {
        broker = broker.substring(7);
    }

    if ((user.length() > 0) != (pass.length() > 0)) {
        server.send(400, "application/json", "{\"error\":\"MQTT username and password must either both be set or both be empty\"}");
        return;
    }

    int colonIdx = broker.lastIndexOf(':');
    if (colonIdx > 0) {
        String embeddedPort = broker.substring(colonIdx + 1);
        broker = broker.substring(0, colonIdx);
        if (portStr.length() == 0) portStr = embeddedPort;
    }

    uint16_t port = portStr.length() > 0 ? (uint16_t)portStr.toInt() : 1883;
    if (port == 0) port = 1883;

    if (mqttClient->saveConfig(broker, port, user, pass)) {
        server.send(200, "application/json", "{\"ok\":true}");
        Serial.println("[WebDashboard] MQTT config saved, reconnecting...");
    } else {
        server.send(500, "application/json", "{\"error\":\"Save failed\"}");
    }
}

void BalboaWebDashboard::handleMqttConfigPage() {
    String html = "<!DOCTYPE html><html><head><meta charset='UTF-8'>"
        "<meta name='viewport' content='width=device-width,initial-scale=1'>"
        "<title>MQTT Einstellungen</title>"
        "<style>"
        "body{font-family:Arial,sans-serif;background:#1a1a2e;color:#eee;margin:0;padding:20px;text-align:center}"
        ".container{max-width:500px;margin:0 auto;background:#16213e;border-radius:15px;padding:20px;box-shadow:0 4px 20px rgba(0,0,0,0.5)}"
        "h1{color:#0f3460;margin:0 0 20px 0}"
        "label{display:block;text-align:left;margin:12px 0 4px;color:#aaa;font-size:13px}"
        "input{width:100%;padding:10px;border-radius:8px;border:1px solid #0f3460;background:#0a0a1a;color:#eee;font-size:16px;box-sizing:border-box}"
        ".btn-save{display:inline-block;margin-top:20px;padding:12px 40px;font-size:18px;font-weight:bold;"
        "border:none;border-radius:10px;cursor:pointer;background:linear-gradient(145deg,#00d4ff,#0099cc);color:#000}"
        ".btn-save:hover{opacity:0.8}"
        ".status{margin-top:15px;padding:10px;border-radius:5px;font-size:14px}"
        ".status-ok{background:#0f3460;color:#00ff88}"
        ".status-err{background:#3d0000;color:#ff4444}"
        ".status-wait{background:#0f3460;color:#ffd700}"
        "a{color:#00d4ff;text-decoration:none}"
        ".indicator{display:inline-block;width:12px;height:12px;border-radius:50%;margin-right:6px;vertical-align:middle}"
        ".ind-on{background:#00ff88}"
        ".ind-off{background:#ff4444}"
        "</style></head><body>"
        "<div class='container'>"
        "<h1>⚙️ MQTT Einstellungen</h1>"
        "<div id='conn-status' style='margin-bottom:15px'></div>"
        "<form id='mqtt-form'>"
        "<label>Broker IP / Hostname</label>"
        "<input type='text' id='broker' placeholder='192.168.1.xxx'>"
        "<label>Port</label>"
        "<input type='number' id='port' value='1883' placeholder='1883'>"
        "<label>Benutzer (optional)</label>"
        "<input type='text' id='user' placeholder='mqtt_user'>"
        "<label>Passwort (optional)</label>"
        "<input type='password' id='pass' placeholder='mqtt_pass'>"
        "<button type='submit' class='btn-save'>💾 Speichern</button>"
        "</form>"
        "<div id='msg' class='status' style='display:none'></div>"
        "<div style='margin-top:20px'><a href='/'>← Zurück zum Dashboard</a></div>"
        "</div>"
        "<script>"
        "function stateMsg(s){"
        "var m={'-4':'Timeout – Broker antwortet nicht','-3':'Verbindung verloren','-2':'TCP-Fehler – Broker nicht erreichbar','-1':'Getrennt','1':'Protokollfehler','2':'Client-ID ungültig','3':'Broker nicht verfügbar','4':'Falsches Passwort','5':'Nicht autorisiert'};"
        "return m[String(s)]?': '+m[String(s)]:'';"
        "}"
        "function loadCfg(){"
        "fetch('/api/mqtt/config').then(r=>r.json()).then(d=>{"
        "if(d.broker)document.getElementById('broker').value=d.broker;"
        "if(d.port)document.getElementById('port').value=d.port;"
        "if(d.user)document.getElementById('user').value=d.user;"
        "var cs=document.getElementById('conn-status');"
        "if(d.configured){"
        "cs.innerHTML='<span class=\"indicator '+(d.connected?'ind-on':'ind-off')+'\"></span>'+"
        "(d.connected?'Verbunden mit '+d.broker:'Nicht verbunden (rc='+d.state+stateMsg(d.state)+') &ndash; '+d.broker+':'+d.port);"
        "}else{cs.innerHTML='<span class=\"indicator ind-off\"></span>Nicht konfiguriert';}"
        "}).catch(e=>console.error(e));}"
        "document.getElementById('mqtt-form').onsubmit=function(e){"
        "e.preventDefault();"
        "var msg=document.getElementById('msg');"
        "msg.style.display='block';msg.className='status status-wait';msg.innerText='Speichere...';"
        "var fd=new FormData();"
        "fd.append('broker',document.getElementById('broker').value);"
        "fd.append('port',document.getElementById('port').value);"
        "fd.append('user',document.getElementById('user').value);"
        "fd.append('pass',document.getElementById('pass').value);"
        "fetch('/api/mqtt/config',{method:'POST',body:fd})"
        ".then(r=>r.json()).then(d=>{"
        "if(d.ok){msg.className='status status-ok';msg.innerText='✓ Gespeichert! Verbinde...';setTimeout(loadCfg,3000);}"
        "else{msg.className='status status-err';msg.innerText='❌ '+d.error;}"
        "}).catch(e=>{msg.className='status status-err';msg.innerText='❌ Fehler: '+e;});"
        "};"
        "loadCfg();"
        "</script></body></html>";
    server.send(200, "text/html", html);
}

void BalboaWebDashboard::handleNotFound() {
    server.send(404, "text/plain", "Not Found");
}
