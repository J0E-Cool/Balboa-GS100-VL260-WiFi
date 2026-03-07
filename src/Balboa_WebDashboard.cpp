/*
 * Balboa Web Dashboard Implementation
 */

#include "Balboa_WebDashboard.h"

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
    if (tempFromSpa) {
        json += "\"temperature\":" + String((int)currentTemp) + ",";
    } else {
        json += "\"temperature\":\"-\",";
    }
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
        "<button id='btn-cool' class='btn btn-cool'"
        " onmousedown='holdStart(\"cool\")' onmouseup='holdStop(\"cool\")' onmouseleave='holdStop(\"cool\")'"
        " ontouchstart='holdStart(\"cool\");event.preventDefault()' ontouchend='holdStop(\"cool\")' ontouchcancel='holdStop(\"cool\")'"
        " style='touch-action:none'>❄️ COOL<br><small>Halten: Temp -</small></button>"
        "<button id='btn-warm' class='btn btn-warm'"
        " onmousedown='holdStart(\"warm\")' onmouseup='holdStop(\"warm\")' onmouseleave='holdStop(\"warm\")'"
        " ontouchstart='holdStart(\"warm\");event.preventDefault()' ontouchend='holdStop(\"warm\")' ontouchcancel='holdStop(\"warm\")'"
        " style='touch-action:none'>🔥 WARM<br><small>Halten: Temp +</small></button><br>"
        "<button class='btn btn-light' onclick='press(\"light\")'>💡 LIGHT<br><small>Beleuchtung</small></button>"
        "<button class='btn btn-jets' onclick='press(\"jets\")'>🌀 JETS<br><small>Pumpe</small></button>"
        "</div>"
        "<div style='margin-top:20px;border-top:2px solid #0f3460;padding-top:20px'>"
        "<div style='font-size:16px;color:#aaa;margin-bottom:10px'>Modus wählen:</div>"
        "<button class='btn-mode btn-mode-slp' onclick='setMode(\"sleep\")'>😴<br>SLEEP</button>"
        "<button class='btn-mode btn-mode-eco' onclick='setMode(\"eco\")'>🌱<br>ECO</button>"
        "<button class='btn-mode btn-mode-std' onclick='setMode(\"standard\")'>⚡<br>STANDARD</button>"
        "</div>"
        "</div>"
        "<script>"
        "function press(btn){"
        "fetch('/api/button/'+btn,{method:'POST'})"
        ".then(r=>r.text())"
        ".then(d=>{document.getElementById('status-msg').innerText='✓ '+btn.toUpperCase()+' gedrückt';updateStatus();})"
        ".catch(e=>document.getElementById('status-msg').innerText='❌ Fehler: '+e);"
        "}"
        "var holdActive={};"
        "function holdStart(btn){"
        "if(holdActive[btn])return;"
        "holdActive[btn]=true;"
        "var el=document.getElementById('btn-'+btn);"
        "if(el){el.style.opacity='0.65';el.style.transform='scale(0.95)';}"
        "fetch('/api/button/'+btn+'/hold',{method:'POST'}).catch(function(){holdActive[btn]=false;});"
        "}"
        "function holdStop(btn){"
        "if(!holdActive[btn])return;"
        "holdActive[btn]=false;"
        "var el=document.getElementById('btn-'+btn);"
        "if(el){el.style.opacity='1';el.style.transform='';}"
        "fetch('/api/button/'+btn+'/release',{method:'POST'}).then(function(){updateStatus();}).catch(function(e){console.error(e);});"
        "}"        "function setMode(mode){"
        "fetch('/api/mode/'+mode,{method:'POST'})"
        ".then(r=>r.text())"
        ".then(d=>{document.getElementById('status-msg').innerText='✓ Modus '+mode.toUpperCase()+' wird gesetzt...';updateStatus();})"
        ".catch(e=>document.getElementById('status-msg').innerText='❌ Fehler: '+e);"
        "}"        "function updateStatus(){"
        "fetch('/api/status')"
        ".then(r=>r.json())"
        ".then(d=>{"
        "document.getElementById('temp').innerText=d.tempFromSpa?parseInt(d.temperature)+'°C':'--°C';"
        "document.getElementById('target').innerText=parseInt(d.targetTemperature)+'°C';"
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
        "setInterval(updateStatus,2000);"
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

void BalboaWebDashboard::handleNotFound() {
    server.send(404, "text/plain", "Not Found");
}
