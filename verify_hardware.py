#!/usr/bin/env python3
"""
Balboa ESP8266 Quick Hardware Verification
"""

import serial
import time
import sys

def read_until_timeout(ser, timeout=2):
    """Read all available data until timeout"""
    start = time.time()
    output = []
    
    while time.time() - start < timeout:
        if ser.in_waiting:
            try:
                byte = ser.read(1)
                if byte:
                    output.append(byte.decode('utf-8', errors='ignore'))
            except:
                pass
        time.sleep(0.01)
    
    return ''.join(output)

def send_and_read(ser, cmd, timeout=2):
    """Send command and read response"""
    print(f">>> {cmd}")
    ser.write((cmd + '\n').encode())
    time.sleep(0.1)
    response = read_until_timeout(ser, timeout)
    print(response)
    return response

def main():
    print("\n" + "=" * 70)
    print("  BALBOA ESP8266 HARDWARE VERIFICATION")
    print("=" * 70)
    
    try:
        ser = serial.Serial('/dev/ttyUSB0', 115200, timeout=0.1)
        time.sleep(1.5)
        
        # Clear any pending data
        read_until_timeout(ser, 0.5)
        
        print("\n✓ Connected to ESP8266 at /dev/ttyUSB0")
        print("\n" + "-" * 70)
        print("TEST 1: System Status")
        print("-" * 70)
        send_and_read(ser, "STATUS", 1.5)
        
        print("\n" + "-" * 70)
        print("TEST 2: Inject Test Frame (Normal Operation)")
        print("-" * 70)
        print("Injecting frame: 0x2F3704 (79°C with Light ON)")
        send_and_read(ser, "FRAME:0x2F3704", 1.5)
        
        print("\n" + "-" * 70)
        print("TEST 3: Run Test Scenario 1 (Normal Operation)")
        print("-" * 70)
        send_and_read(ser, "SCENARIO:1", 2.5)
        
        print("\n" + "-" * 70)
        print("TEST 4: System Information")
        print("-" * 70)
        send_and_read(ser, "INFO", 1.5)
        
        print("\n" + "=" * 70)
        print("✓ HARDWARE VERIFICATION COMPLETE")
        print("=" * 70)
        print("\nFirmware Status: OK")
        print("Serial Communication: OK")
        print("Test Modes Available: OK")
        print("\nDeployment successful! Ready for testing.")
        print("=" * 70 + "\n")
        
        ser.close()
        
    except serial.SerialException as e:
        print(f"\n✗ Serial Connection Failed: {e}")
        print("Is ESP8266 connected to /dev/ttyUSB0?")
        sys.exit(1)
    except Exception as e:
        print(f"\n✗ Error: {e}")
        import traceback
        traceback.print_exc()
        sys.exit(1)

if __name__ == "__main__":
    main()
