#!/usr/bin/env python3
"""
GPIO Test - Toggle specific pin for oscilloscope verification
"""

import serial
import time

PORT = '/dev/ttyUSB0'
BAUD = 115200

print("=" * 70)
print("  GPIO PIN TEST - Find the correct pin on oscilloscope")
print("=" * 70)
print()
print("Available test commands:")
print("  TEST:WARM   - Toggle D1 (GPIO5) 10 times, 200ms pulses")
print("  TEST:COOL   - Toggle D2 (GPIO4) 10 times, 200ms pulses")
print("  TEST:LIGHT  - Toggle D4 (GPIO2) 10 times, 200ms pulses")
print("  TEST:JETS   - Toggle D3 (GPIO0) 10 times, 200ms pulses")
print()
print("Connect your oscilloscope probe to the pin you want to test,")
print("then type the command below.")
print()

# Try different pins
pins = {
    '1': ('WARM', 'D1', 'GPIO5'),
    '2': ('COOL', 'D2', 'GPIO4'),
    '3': ('LIGHT', 'D4', 'GPIO2'),
    '4': ('JETS', 'D3', 'GPIO0')
}

print("Quick test menu:")
for key, (name, d_pin, gpio) in pins.items():
    print(f"  {key} - Test {name:5s} on {d_pin:3s} ({gpio})")
print("  q - Quit")
print()

try:
    ser = serial.Serial(PORT, BAUD, timeout=0.5)
    time.sleep(0.5)
    
    while True:
        choice = input("Select pin to test (1-4) or q: ").strip()
        
        if choice.lower() == 'q':
            break
            
        if choice in pins:
            name, d_pin, gpio = pins[choice]
            print(f"\n→ Testing {name} on {d_pin} ({gpio})")
            print(f"→ Watch oscilloscope - you should see 10x 200ms pulses")
            print(f"→ Oszilloskop settings: 100ms/Div, Trigger: Falling Edge\n")
            
            # Send test command multiple times to ensure toggling
            for i in range(10):
                cmd = f"TESTPIN:{name}\n"
                ser.write(cmd.encode())
                print(f"  Pulse {i+1}/10 sent to {name}...", end='\r', flush=True)
                time.sleep(0.2)  # 200ms
                
            print("\n✓ Test complete - did you see it on the oscilloscope?")
            
            # Read any response
            time.sleep(0.3)
            if ser.in_waiting:
                response = ser.read(ser.in_waiting).decode('utf-8', errors='replace')
                if response.strip():
                    print(f"ESP response: {response}")
            print()
        else:
            print("Invalid choice!\n")
    
    ser.close()
    print("\nDone!")
    
except Exception as e:
    print(f"Error: {e}")
