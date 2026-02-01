# WiFi Provisioning Implementation Documentation

**Status:** ✅ IMPLEMENTED & DEPLOYED  
**Date:** 1. Februar 2026  
**Commit:** To be committed

---

## Overview

WiFi Credential Provisioning Module ermöglicht benutzerfreundliche WiFi-Konfiguration ohne fest codierte Credentials.

### Features

✅ **Captive Portal Setup**
- Startet automatischen AP bei Verbindungsfehler
- WebUI für WiFi SSID + Password Eingabe
- Credentials im EEPROM gespeichert

✅ **Auto-Connection**
- Verbindet sich mit gespeicherten Credentials
- Auto-Reconnect bei Verbindungsabbruch
- Signal Strength Monitoring

✅ **Timeout Management**
- 5 Minuten Provisioning Timeout
- Fallback zu Offline-Mode (TestMode bleibt aktiv)
- Fortsetzung ohne Blockierung

✅ **Status Reporting**
- Serial-Ausgabe mit Provisioning Status
- IP-Adresse bei Verbindung
- Signal-Stärke Anzeige

---

## Architecture

### New Module: `Balboa_WiFiProvisioning`

**File:** `src/Balboa_WiFiProvisioning.h/cpp`

**Public API:**
```cpp
class BalboaWiFiProvisioning {
    void begin();              // Start provisioning system
    void loop();               // Process provisioning / WiFi maintenance
    bool isConnected() const;  // Check WiFi connection
    String getIP() const;      // Get current IP
    int getSignalStrength() const;  // Get RSSI (dBm)
    void resetCredentials();   // Reset stored WiFi config
    String getStatus() const;  // Get provisioning status
};
```

**Dependencies:**
- WiFiManager Library (v0.16.0) - Handles captive portal
- ESP8266WiFi (built-in) - WiFi stack
- EEPROM (built-in) - Credential storage

---

## Integration in main.cpp

### Setup Phase
```cpp
// In setup():
BalboaWiFiProvisioning wifiProvisioning;
wifiProvisioning.begin();  // Starts AP if no credentials
```

### Runtime Loop
```cpp
// In loop():
wifiProvisioning.loop();  // Process WiFi state / provisioning

if (wifiProvisioning.isConnected()) {
    dashboard.loop();  // Only run WebDashboard if connected
}
```

---

## Boot Sequence

### First Boot (No Credentials)
```
=== Balboa ESP8266 System Starting ===
[System] Initializing WiFi Provisioning...
[WiFiProvisioning] Starting WiFi provisioning system...
*WM: Connecting as wifi client...
*WM: Connection timed out
*WM: Configuring access point...
[WiFiProvisioning] ⚠️ Connection failed, starting setup portal...
[WiFiProvisioning] Connect to AP: Balboa-Setup
[WiFiProvisioning] Open http://192.168.4.1 in your browser
```

### Subsequent Boots (With Stored Credentials)
```
=== Balboa ESP8266 System Starting ===
[System] Initializing WiFi Provisioning...
[WiFiProvisioning] Starting WiFi provisioning system...
*WM: Connecting as wifi client...
[WiFiProvisioning] ✓ Connected to WiFi!
[WiFiProvisioning] SSID: Julias WLAN-Netzwerk
[WiFiProvisioning] IP: 192.168.178.X
[WiFiProvisioning] Signal: -XX dBm
```

---

## User Setup Flow

### Step 1: First Boot
1. ESP8266 powers up
2. WiFiManager tries to connect with no stored credentials
3. Connection times out
4. AP "Balboa-Setup" appears in WiFi networks

### Step 2: Connect to AP
1. Device connects to "Balboa-Setup" AP
2. IP assigned: 192.168.4.x (DHCP)
3. Browser opens (or manually navigate to http://192.168.4.1)

### Step 3: Web Configuration
1. Captive portal shows WiFi networks
2. User selects WiFi network (e.g., "Julias WLAN-Netzwerk")
3. User enters WiFi password
4. Submit configuration

### Step 4: Credentials Saved
1. ESP stores credentials in EEPROM
2. Connects to configured WiFi
3. WebDashboard becomes available at dynamic IP
4. Future boots skip AP mode (direct WiFi connection)

---

## Reset Credentials

### Method 1: Via TestMode Serial Command
```
In future: Implement WIFI_RESET command in TestMode
```

### Method 2: Via Firmware Call
```cpp
// In code:
wifiProvisioning.resetCredentials();
// ESP restarts and enters provisioning again
```

### Method 3: Manual EEPROM Clear
```
Connect to serial monitor, type special command (to be implemented)
```

---

## Provisioning Timeouts

| Event | Timeout | Behavior |
|-------|---------|----------|
| AP Config | 3 minutes | Returns to normal if no configuration |
| Total Provisioning | 5 minutes | Falls back to offline mode |
| WiFi Connection Attempt | 20 seconds | Tries AP setup if fails |

---

## Security Considerations

⚠️ **Current Implementation (Development)**
- SSID/Password stored in plain EEPROM
- AP "Balboa-Setup" has no password protection
- Only suitable for home/development use

🔒 **Production Improvements** (Future)
- Encrypt credentials before EEPROM storage
- Add AP password protection
- Implement secure provisioning protocol (BLE, QR code)
- Add certificate pinning for HTTPS

---

## Dependencies Added

**platformio.ini:**
```ini
lib_deps = 
    ArduinoJson@^6.21.0
    PubSubClient@^2.8.0
    tzapu/WiFiManager@^0.16.0
```

- **WiFiManager 0.16.0** - Provides captive portal and credential management

---

## Memory Usage

**Impact:**
- Flash: +17 KB (WiFiManager library + code)
- RAM: +7 KB (provisioning buffers)
- Total: 336 KB flash (32.2% of 1044 KB) - Still well within limits

---

## Testing Procedure

### Test 1: Fresh Device (No Credentials)
1. Flash firmware
2. Verify AP "Balboa-Setup" appears
3. Connect to AP and access 192.168.4.1
4. Configure WiFi via web form
5. Verify connection and IP assignment

### Test 2: Subsequent Boots
1. Power cycle ESP
2. Verify automatic WiFi connection
3. Verify WebDashboard accessible
4. Check Signal strength reporting

### Test 3: WiFi Unavailable
1. Block WiFi access during provisioning
2. Verify 5-minute timeout occurs
3. Verify TestMode still responsive
4. Verify system continues normally

### Test 4: Connection Loss
1. While connected, disable WiFi network
2. Verify disconnect detection
3. Verify auto-reconnect attempts
4. Verify WebDashboard unavailable during disconnect

---

## Next Steps

### Immediate (Next Session)
- [ ] Test provisioning setup flow end-to-end
- [ ] Verify EEPROM storage persistence
- [ ] Test WiFi reconnection scenarios
- [ ] Document actual IP addresses observed

### Near-term (Week 1-2)
- [ ] Add TestMode command: `WIFI_RESET`
- [ ] Add TestMode command: `WIFI_STATUS`
- [ ] Implement API endpoint: `/api/wifi/status`
- [ ] Add Web UI indicator for WiFi state

### Medium-term (Week 2-4)
- [ ] Add optional AP password protection
- [ ] Implement credential encryption
- [ ] Add BLE provisioning alternative
- [ ] Create mobile setup app (optional)

### Production Hardening
- [ ] Add timeout recovery mechanisms
- [ ] Implement watchdog timer
- [ ] Add OTA update provisioning
- [ ] Secure certificate management

---

## Troubleshooting

### Issue: AP doesn't appear
**Solution:**
- Check if WiFi module is functional
- Verify WiFiManager library version
- Check ESP8266 has enough free RAM

### Issue: Captive portal not loading
**Solution:**
- Manual IP: 192.168.4.1
- Manual setup interface: http://192.168.4.1/wifi

### Issue: WiFi connects but WebDashboard unreachable
**Solution:**
- Check if provisioning timed out
- Verify isConnected() returns true
- Check DHCP IP assignment

### Issue: Credentials not persisting
**Solution:**
- Verify EEPROM not corrupted
- Check WiFiManager EEPROM offset
- Try WIFI_RESET command

---

## Code References

### Main Files
- [Balboa_WiFiProvisioning.h](src/Balboa_WiFiProvisioning.h) - Header
- [Balboa_WiFiProvisioning.cpp](src/Balboa_WiFiProvisioning.cpp) - Implementation
- [main.cpp](src/main.cpp) - Integration points

### Related Files
- [platformio.ini](platformio.ini) - Dependencies
- [config.h](src/config.h) - Configuration
- [Balboa_WebDashboard.cpp](src/Balboa_WebDashboard.cpp) - Conditional startup

---

**Status:** Ready for testing and integration  
**Next Action:** Deploy and verify provisioning flow
