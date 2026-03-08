#!/usr/bin/env python3
"""
ESP8266 Boot Message Reader
Tries different baud rates to read boot messages
"""

import serial
import time
import sys

PORT = '/dev/ttyUSB0'

print("=" * 70)
print("ESP8266 BOOT MESSAGE READER")
print("=" * 70)
print("\nTrying different baud rates to find boot messages...")
print("This will help diagnose why ESP is rebooting\n")

# ESP8266 uses 74880 for boot messages, then switches to firmware baudrate
bauds = [74880, 115200, 9600, 57600]

for baud in bauds:
    print(f"\n--- Trying {baud} baud ---")
    try:
        ser = serial.Serial(PORT, baud, timeout=0.1)
        time.sleep(0.5)
        
        # Read for 3 seconds
        start = time.time()
        data_received = False
        
        while (time.time() - start) < 3:
            if ser.in_waiting:
                try:
                    data = ser.read(ser.in_waiting)
                    text = data.decode('utf-8', errors='replace')
                    if text.strip():
                        print(text, end='', flush=True)
                        data_received = True
                except:
                    pass
            time.sleep(0.01)
        
        ser.close()
        
        if not data_received:
            print("(no readable data)")
    
    except Exception as e:
        print(f"Error: {e}")

print("\n\n" + "=" * 70)
print("ANALYSIS:")
print("=" * 70)
print("If you see repeated boot messages:")
print("  → ESP is in a boot loop (firmware crash or hardware issue)")
print("If you see garbled text at all bauds:")
print("  → Hardware problem or brown-out")
print("If you see clear text at 74880:")
print("  → Normal boot messages")
print("If you see clear text at 115200:")
print("  → Firmware is running normally")
