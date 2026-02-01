#!/usr/bin/env python3
"""
Balboa ESP8266 Hardware Test Script
Tests the deployed firmware on physical ESP8266 via Serial
"""

import serial
import time
import sys

def read_serial_lines(ser, timeout=3, num_lines=None):
    """Read lines from serial until timeout or num_lines reached"""
    start = time.time()
    lines = []
    
    while time.time() - start < timeout:
        if ser.in_waiting:
            try:
                line = ser.readline().decode('utf-8', errors='ignore').strip()
                if line:
                    lines.append(line)
                    print(line)
                    if num_lines and len(lines) >= num_lines:
                        break
            except:
                pass
        time.sleep(0.01)
    
    return lines

def send_command(ser, cmd):
    """Send command and read response"""
    print(f"\n>>> Sending: {cmd}")
    ser.write((cmd + '\n').encode())
    time.sleep(0.5)
    return read_serial_lines(ser, timeout=2)

def main():
    print("=" * 60)
    print("Balboa ESP8266 Hardware Test")
    print("=" * 60)
    
    try:
        # Connect to ESP8266
        print("\nConnecting to /dev/ttyUSB0 at 115200 baud...")
        ser = serial.Serial('/dev/ttyUSB0', 115200, timeout=1)
        time.sleep(2)
        
        print("✓ Connected!")
        
        # Read initial boot output
        print("\n--- Boot Output ---")
        read_serial_lines(ser, timeout=3)
        
        # Test 1: HELP command
        print("\n" + "=" * 60)
        print("Test 1: HELP Command")
        print("=" * 60)
        send_command(ser, "HELP")
        
        # Test 2: STATUS command
        print("\n" + "=" * 60)
        print("Test 2: STATUS Command")
        print("=" * 60)
        send_command(ser, "STATUS")
        
        # Test 3: INFO command
        print("\n" + "=" * 60)
        print("Test 3: INFO Command")
        print("=" * 60)
        send_command(ser, "INFO")
        
        # Test 4: Run SCENARIO:1
        print("\n" + "=" * 60)
        print("Test 4: Normal Operation (SCENARIO:1)")
        print("=" * 60)
        send_command(ser, "SCENARIO:1")
        read_serial_lines(ser, timeout=5)
        
        # Test 5: Run SCENARIO:2 (Temperature adjustment)
        print("\n" + "=" * 60)
        print("Test 5: Temperature Adjustment (SCENARIO:2)")
        print("=" * 60)
        send_command(ser, "SCENARIO:2")
        read_serial_lines(ser, timeout=5)
        
        print("\n" + "=" * 60)
        print("✓ Hardware Test Complete!")
        print("=" * 60)
        
        ser.close()
        
    except serial.SerialException as e:
        print(f"✗ Serial Error: {e}")
        sys.exit(1)
    except KeyboardInterrupt:
        print("\n✗ Test interrupted by user")
        sys.exit(1)
    except Exception as e:
        print(f"✗ Error: {e}")
        sys.exit(1)

if __name__ == "__main__":
    main()
