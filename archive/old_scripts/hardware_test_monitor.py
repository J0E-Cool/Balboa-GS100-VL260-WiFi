#!/usr/bin/env python3
"""
Hardware Test Monitor - Shows all 7 test modes
Runs for 75 seconds to capture complete test cycle
"""

import serial
import time
from datetime import datetime

PORT = '/dev/ttyUSB0'
BAUD = 115200
DURATION = 75  # 7 modes × 10s + 5s buffer

def timestamp():
    return datetime.now().strftime('%H:%M:%S')

print("=" * 70)
print("  HARDWARE TEST MONITOR - 7 Test Modes (70 seconds)")
print("=" * 70)
print(f"Port: {PORT} @ {BAUD} baud")
print(f"Duration: {DURATION} seconds")
print()
print("Watch your oscilloscope for:")
print("  Mode 1 (0-10s):   PIN SWEEP - Each pin goes HIGH for 1s")
print("  Mode 2 (10-20s):  FREQUENCY TEST - 1Hz, 10Hz, 100Hz, 1kHz on D5")
print("  Mode 3 (20-30s):  BUTTON SIMULATION - 120ms pulses")
print("  Mode 4 (30-40s):  INPUT MONITOR - Watching D6")
print("  Mode 5 (40-50s):  ALL HIGH - All pins to 3.3V")
print("  Mode 6 (50-60s):  ALL LOW - All pins to 0V")
print("  Mode 7 (60-70s):  BLINK - All pins synchronized blink")
print("=" * 70)
print()

try:
    ser = serial.Serial(PORT, BAUD, timeout=0.1)
    time.sleep(1)
    
    # Send RESTART to start fresh cycle
    ser.write(b'RESTART\n')
    time.sleep(0.5)
    
    print(f"[{timestamp()}] Test started - monitoring for {DURATION} seconds...")
    print()
    
    start = time.time()
    last_mode_announcement = time.time()
    
    while (time.time() - start) < DURATION:
        elapsed = int(time.time() - start)
        
        # Announce mode changes every 10 seconds
        if elapsed > 0 and elapsed % 10 == 0 and (time.time() - last_mode_announcement) > 9:
            mode_num = (elapsed // 10) + 1
            if mode_num <= 7:
                print()
                print(f"[{timestamp()}] ===== SWITCHING TO MODE {mode_num} (t={elapsed}s) =====")
                print()
                last_mode_announcement = time.time()
        
        if ser.in_waiting:
            try:
                data = ser.read(ser.in_waiting)
                text = data.decode('utf-8', errors='replace')
                if text.strip():
                    for line in text.split('\n'):
                        if line.strip():
                            print(f"[{timestamp()}] {line}")
            except:
                pass
        
        time.sleep(0.01)
    
    ser.close()
    
    print()
    print("=" * 70)
    print(f"[{timestamp()}] Test cycle complete!")
    print("=" * 70)
    
except KeyboardInterrupt:
    print("\n\nStopped by user")
except Exception as e:
    print(f"Error: {e}")
