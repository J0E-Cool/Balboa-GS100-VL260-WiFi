#!/usr/bin/env python3
"""
Simple Serial Reader - Just reads whatever comes from ESP8266
No commands, just listening
"""

import serial
import time
import sys

PORT = '/dev/ttyUSB0'
BAUD = 115200

print(f"Connecting to {PORT} @ {BAUD} baud...")
print("Reading raw data for 10 seconds...")
print("Press Ctrl+C to stop")
print("=" * 70)

try:
    ser = serial.Serial(PORT, BAUD, timeout=0.1)
    time.sleep(1)
    
    start = time.time()
    while (time.time() - start) < 10:
        if ser.in_waiting:
            try:
                data = ser.read(ser.in_waiting)
                print(data.decode('utf-8', errors='replace'), end='', flush=True)
            except Exception as e:
                print(f"\nError: {e}")
        time.sleep(0.01)
    
    ser.close()
    print("\n\n" + "=" * 70)
    print("Done")
    
except KeyboardInterrupt:
    print("\n\nStopped by user")
except Exception as e:
    print(f"Error: {e}")
    sys.exit(1)
