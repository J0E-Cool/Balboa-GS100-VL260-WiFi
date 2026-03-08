#include "Balboa_WebDashboard.h"

BalboaWebDashboard::BalboaWebDashboard(uint16_t port) 
    : server(port) {
}

void BalboaWebDashboard::begin() {
    server.on("/", [this]() { handleRoot(); });
    server.on("/api/status", [this]() { handleAPI(); });
    server.on("/api/inject", HTTP_POST, [this]() { handleInjectFrame(); });
    server.on("/api/scenario", HTTP_POST, [this]() { handleRunScenario(); });
    server.on("/api/stop", HTTP_POST, [this]() { handleStop(); });
    server.onNotFound([this]() { handleNotFound(); });
    
    server.begin();
    Serial.println("[WEB] Dashboard started on port 80");
}

void BalboaWebDashboard::loop() {
    server.handleClient();
}

void BalboaWebDashboard::stop() {
    server.stop();
}

void BalboaWebDashboard::onFrameInjected(FrameCallback callback) {
    frameCallback = callback;
}

void BalboaWebDashboard::setTemperature(float temp) {
    currentTemp = temp;
}

void BalboaWebDashboard::setTargetTemperature(float temp) {
    targetTemp = temp;
}

void BalboaWebDashboard::setHeater(bool state) {
    heater = state;
}

void BalboaWebDashboard::setJets(bool state) {
    jets = state;
}

void BalboaWebDashboard::setLight(bool state) {
    light = state;
}

void BalboaWebDashboard::setStatusMessage(const String& status) {
    statusMessage = status;
}

void BalboaWebDashboard::setMode(const String& mode) {
    spaMode = mode;
}

void BalboaWebDashboard::handleRoot() {
    server.send(200, "text/html", generateHTML());
}

void BalboaWebDashboard::handleAPI() {
    server.send(200, "application/json", generateStatusJSON());
}

void BalboaWebDashboard::handleInjectFrame() {
    if (!server.hasArg("frame")) {
        server.send(400, "application/json", "{\"error\":\"Missing frame parameter\"}");
        return;
    }
    
    String frameStr = server.arg("frame");
    if (frameStr.startsWith("0x") || frameStr.startsWith("0X")) {
        frameStr = frameStr.substring(2);
    }
    
    uint32_t frame = 0;
    for (int i = 0; i < frameStr.length(); i++) {
        char c = frameStr[i];
        frame = (frame << 4) | (isdigit(c) ? (c - '0') : (toupper(c) - 'A' + 10));
    }
    
    addToHistory(frame);
    
    if (frameCallback) {
        frameCallback(frame);
    }
    
    server.send(200, "application/json", 
        "{\"status\":\"Frame injected\",\"frame\":\"0x" + String(frame, HEX) + "\"}");
}

void BalboaWebDashboard::handleRunScenario() {
    if (!server.hasArg("scenario")) {
        server.send(400, "application/json", "{\"error\":\"Missing scenario parameter\"}");
        return;
    }
    
    int scenario = server.arg("scenario").toInt();
    
    // TODO: Integrate with BalboaTestMode to run scenarios
    server.send(200, "application/json", 
        "{\"status\":\"Scenario " + String(scenario) + " requested\"}");
}

void BalboaWebDashboard::handleStop() {
    server.send(200, "application/json", "{\"status\":\"Stopped\"}");
}

void BalboaWebDashboard::handleNotFound() {
    server.send(404, "text/plain", "Not Found");
}

String BalboaWebDashboard::generateHTML() const {
    return R"(
<!DOCTYPE html>
<html>
<head>
    <title>Balboa Test Dashboard</title>
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <style>
        * { margin: 0; padding: 0; box-sizing: border-box; }
        body {
            font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif;
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            min-height: 100vh;
            padding: 20px;
        }
        .container {
            max-width: 900px;
            margin: 0 auto;
            background: white;
            border-radius: 12px;
            box-shadow: 0 20px 60px rgba(0,0,0,0.3);
            padding: 30px;
        }
        h1 {
            color: #333;
            margin-bottom: 10px;
            font-size: 28px;
        }
        .subtitle {
            color: #999;
            margin-bottom: 30px;
            font-size: 14px;
        }
        .grid {
            display: grid;
            grid-template-columns: 1fr 1fr;
            gap: 20px;
            margin-bottom: 30px;
        }
        .card {
            background: #f8f9fa;
            border: 2px solid #e9ecef;
            border-radius: 8px;
            padding: 20px;
        }
        .card h2 {
            font-size: 16px;
            color: #667eea;
            margin-bottom: 15px;
            text-transform: uppercase;
            letter-spacing: 1px;
        }
        .stat {
            display: flex;
            justify-content: space-between;
            align-items: center;
            padding: 8px 0;
            border-bottom: 1px solid #e9ecef;
        }
        .stat:last-child {
            border-bottom: none;
        }
        .stat-label {
            color: #666;
            font-size: 14px;
        }
        .stat-value {
            font-weight: bold;
            font-size: 16px;
            color: #333;
        }
        .status-on { color: #28a745; }
        .status-off { color: #dc3545; }
        
        .frame-display {
            background: #2c3e50;
            color: #ecf0f1;
            font-family: 'Courier New', monospace;
            padding: 15px;
            border-radius: 6px;
            font-size: 14px;
            line-height: 1.6;
            margin-bottom: 15px;
        }
        
        .input-group {
            display: flex;
            gap: 10px;
            margin-bottom: 15px;
        }
        .input-group input {
            flex: 1;
            padding: 10px 15px;
            border: 2px solid #e9ecef;
            border-radius: 6px;
            font-size: 14px;
            transition: border-color 0.3s;
        }
        .input-group input:focus {
            outline: none;
            border-color: #667eea;
        }
        
        .button-group {
            display: flex;
            gap: 10px;
            flex-wrap: wrap;
        }
        button {
            padding: 10px 20px;
            border: none;
            border-radius: 6px;
            font-size: 14px;
            font-weight: bold;
            cursor: pointer;
            transition: all 0.3s;
        }
        .btn-primary {
            background: #667eea;
            color: white;
            flex: 1;
            min-width: 120px;
        }
        .btn-primary:hover {
            background: #5568d3;
            box-shadow: 0 5px 15px rgba(102, 126, 234, 0.4);
        }
        .btn-secondary {
            background: #e9ecef;
            color: #333;
            flex: 1;
            min-width: 100px;
        }
        .btn-secondary:hover {
            background: #dee2e6;
        }
        .btn-small {
            padding: 6px 12px;
            font-size: 12px;
            flex: 0;
        }
        
        .scenario-list {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(150px, 1fr));
            gap: 10px;
            margin-top: 15px;
        }
        
        .history {
            background: #f8f9fa;
            border: 2px solid #e9ecef;
            border-radius: 8px;
            padding: 15px;
            max-height: 200px;
            overflow-y: auto;
        }
        .history-item {
            font-family: 'Courier New', monospace;
            font-size: 12px;
            padding: 5px;
            color: #666;
            border-bottom: 1px solid #e9ecef;
        }
        .history-item:last-child {
            border-bottom: none;
        }
        
        @media (max-width: 768px) {
            .grid { grid-template-columns: 1fr; }
            .scenario-list { grid-template-columns: 1fr; }
        }
    </style>
</head>
<body>
    <div class="container">
        <h1>🛁 Balboa Test Dashboard</h1>
        <p class="subtitle">ESP8266 Test Mode - Frame Injection & Monitoring</p>
        
        <div class="grid">
            <!-- Status Panel -->
            <div class="card">
                <h2>Current Status</h2>
                <div class="stat">
                    <span class="stat-label">Current Temp</span>
                    <span class="stat-value" id="temp">--°F</span>
                </div>
                <div class="stat">
                    <span class="stat-label">Target Temp</span>
                    <span class="stat-value" id="target">--°F</span>
                </div>
                <div class="stat">
                    <span class="stat-label">Mode</span>
                    <span class="stat-value" id="mode">--</span>
                </div>
                <div class="stat">
                    <span class="stat-label">Status</span>
                    <span class="stat-value" id="status">OK</span>
                </div>
            </div>
            
            <!-- Binary Sensors -->
            <div class="card">
                <h2>Binary Sensors</h2>
                <div class="stat">
                    <span class="stat-label">Heater</span>
                    <span class="stat-value status-off" id="heater">OFF</span>
                </div>
                <div class="stat">
                    <span class="stat-label">Jets</span>
                    <span class="stat-value status-off" id="jets">OFF</span>
                </div>
                <div class="stat">
                    <span class="stat-label">Light</span>
                    <span class="stat-value status-off" id="light">OFF</span>
                </div>
            </div>
        </div>
        
        <!-- Frame Injection -->
        <div class="card">
            <h2>Frame Injection</h2>
            <div class="frame-display" id="frameDisplay">0x000000</div>
            
            <div class="input-group">
                <input type="text" id="frameInput" placeholder="Enter hex frame (e.g., 0x2F3704)" value="0x2F3704">
                <button class="btn-primary btn-small" onclick="injectFrame()">Inject</button>
            </div>
            
            <h3 style="margin-top: 20px; margin-bottom: 10px; font-size: 14px; color: #667eea;">Test Scenarios</h3>
            <div class="scenario-list">
                <button class="btn-secondary btn-small" onclick="runScenario(1)">Normal Ops</button>
                <button class="btn-secondary btn-small" onclick="runScenario(2)">Temp Change</button>
                <button class="btn-secondary btn-small" onclick="runScenario(3)">Heater On</button>
                <button class="btn-secondary btn-small" onclick="runScenario(4)">Error Code</button>
                <button class="btn-secondary btn-small" onclick="runScenario(5)">Lights/Jets</button>
                <button class="btn-secondary btn-small" onclick="runScenario(6)">Boot Seq</button>
            </div>
            
            <h3 style="margin-top: 20px; margin-bottom: 10px; font-size: 14px; color: #667eea;">Injection History</h3>
            <div class="history" id="history">
                <div class="history-item">No frames injected yet</div>
            </div>
        </div>
    </div>
    
    <script>
        const updateInterval = setInterval(updateStatus, 1000);
        
        function updateStatus() {
            fetch('/api/status')
                .then(r => r.json())
                .then(data => {
                    document.getElementById('temp').textContent = data.temperature + '°F';
                    document.getElementById('target').textContent = data.target + '°F';
                    document.getElementById('mode').textContent = data.mode;
                    document.getElementById('status').textContent = data.status;
                    
                    document.getElementById('heater').textContent = data.heater ? 'ON' : 'OFF';
                    document.getElementById('heater').className = 'stat-value ' + (data.heater ? 'status-on' : 'status-off');
                    
                    document.getElementById('jets').textContent = data.jets ? 'ON' : 'OFF';
                    document.getElementById('jets').className = 'stat-value ' + (data.jets ? 'status-on' : 'status-off');
                    
                    document.getElementById('light').textContent = data.light ? 'ON' : 'OFF';
                    document.getElementById('light').className = 'stat-value ' + (data.light ? 'status-on' : 'status-off');
                })
                .catch(e => console.error('Update failed:', e));
        }
        
        function injectFrame() {
            const frame = document.getElementById('frameInput').value;
            fetch('/api/inject', {
                method: 'POST',
                body: 'frame=' + encodeURIComponent(frame)
            })
            .then(r => r.json())
            .then(data => {
                document.getElementById('frameDisplay').textContent = data.frame;
                addToHistory(data.frame);
            });
        }
        
        function runScenario(num) {
            fetch('/api/scenario', {
                method: 'POST',
                body: 'scenario=' + num
            }).then(r => r.json());
        }
        
        function addToHistory(frame) {
            const history = document.getElementById('history');
            const item = document.createElement('div');
            item.className = 'history-item';
            item.textContent = new Date().toLocaleTimeString() + ' - ' + frame;
            history.insertBefore(item, history.firstChild);
            
            // Keep max 10 items
            while (history.children.length > 10) {
                history.removeChild(history.lastChild);
            }
        }
        
        // Initial update
        updateStatus();
    </script>
</body>
</html>
    )";
}

String BalboaWebDashboard::generateStatusJSON() const {
    return "{\"temperature\":" + String(currentTemp, 1) + 
           ",\"target\":" + String(targetTemp, 1) + 
           ",\"heater\":" + (heater ? "true" : "false") +
           ",\"jets\":" + (jets ? "true" : "false") +
           ",\"light\":" + (light ? "true" : "false") +
           ",\"mode\":\"" + spaMode +
           "\",\"status\":\"" + statusMessage + "\"}";
}

void BalboaWebDashboard::addToHistory(uint32_t frame) {
    if (historyCount >= MAX_HISTORY) {
        // Remove oldest (first) entry
        int firstNewline = injectionHistory.indexOf('\n');
        if (firstNewline > 0) {
            injectionHistory = injectionHistory.substring(firstNewline + 1);
        }
    } else {
        historyCount++;
    }
    
    if (injectionHistory.length() > 0) {
        injectionHistory += "\n";
    }
    
    char buffer[20];
    sprintf(buffer, "0x%06X", frame);
    injectionHistory += buffer;
}
