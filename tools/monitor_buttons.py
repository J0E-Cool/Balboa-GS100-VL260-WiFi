#!/usr/bin/env python3
"""
Monitor serial output for button presses
Click buttons in WebUI and see if they appear here
"""

import serial
import time

PORT = '/dev/ttyUSB0'
BAUD = 115200
DURATION = 15

print("=" * 60)
print("  BUTTON MONITOR - Click buttons in WebUI now!")
print("=" * 60)
print(f"Listening to {PORT} for {DURATION} seconds...")
print()

try:
    ser = serial.Serial(PORT, BAUD, timeout=0.1)
    start = time.time()
    
    while (time.time() - start) < DURATION:
        if ser.in_waiting:
            data = ser.read(ser.in_waiting)
            text = data.decode('utf-8', errors='replace')
            if text.strip():
                print(text, end='', flush=True)
        time.sleep(0.01)
    
    ser.close()
    print()
    print("=" * 60)
    print("Done - did you see button press messages?")
    print("=" * 60)
    
except Exception as e:
    print(f"Error: {e}")
