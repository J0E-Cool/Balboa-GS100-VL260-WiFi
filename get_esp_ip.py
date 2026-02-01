#!/usr/bin/env python3
"""
Script um die IP-Adresse des ESP zu ermitteln
durch einen Reboot und Auslesen der Boot-Ausgabe
"""

import serial
import time
import subprocess
import os
import signal

# Töte alle platformio Monitor Prozesse
os.system("pkill -f 'platformio device monitor' 2>/dev/null")
time.sleep(1)

try:
    # Öffne Serial Port
    ser = serial.Serial('/dev/ttyUSB0', 115200, timeout=2)
    print("[*] Serial Port geöffnet")
    time.sleep(0.5)
    
    # Triggere Reset via DTR
    print("[*] Triggere ESP Reset...")
    ser.setDTR(False)
    time.sleep(0.1)
    ser.setDTR(True)
    time.sleep(1)
    
    # Lese Boot-Output
    print("[*] Warte auf Boot-Output...\n")
    print("=" * 60)
    
    boot_output = ""
    start_time = time.time()
    while time.time() - start_time < 15:  # 15 Sekunden warten
        if ser.in_waiting:
            try:
                byte = ser.read(1)
                char = byte.decode('utf-8', errors='ignore')
                print(char, end='', flush=True)
                boot_output += char
            except:
                pass
        time.sleep(0.01)
    
    print("\n" + "=" * 60)
    
    # Suche IP-Adresse im Output
    if "[WiFi]" in boot_output and "IP:" in boot_output:
        for line in boot_output.split('\n'):
            if "IP:" in line:
                print(f"\n✓ GEFUNDEN: {line}")
    elif "[WiFi]" in boot_output:
        print("\n⚠ WiFi-Output gefunden, aber keine IP-Adresse")
        print("Das kann bedeuten, dass WiFi nicht verbunden ist")
    else:
        print("\n⚠ Kein WiFi-Output gefunden")
        print("Prüfe: SSID und Passwort in config.h")
    
    ser.close()
    print("\n[+] Fertig!")
    
except Exception as e:
    print(f"[!] Fehler: {e}")
    import traceback
    traceback.print_exc()
