#!/usr/bin/env python3

"""
Balboa ESP8266 Serial Test Monitor
Interactive testing interface for the Balboa Test Mode
"""

import serial
import sys
import time

PORT = "/dev/ttyUSB0"
BAUD_RATE = 115200

def print_header():
    print("\n╔════════════════════════════════════════════════════════╗")
    print("║     Balboa ESP8266 Serial Test Monitor               ║")
    print("╚════════════════════════════════════════════════════════╝\n")

def print_commands():
    print("\n📋 Available Commands:")
    print("─" * 50)
    print("FRAME:0xHHHHHH        Inject single frame (hex)")
    print("SCENARIO:N            Run scenario 1-6")
    print("SEQUENCE:0xF1,0xF2   Run frame sequence")
    print("STOP                  Stop running sequence")
    print("STATUS                Show test status")
    print("INFO                  Show last frame details")
    print("HELP                  Show help message")
    print("─" * 50)
    
    print("\n🎬 Quick Scenarios:")
    print("─" * 50)
    print("1 = Normal Operation (79°F, Light ON)")
    print("2 = Temperature Adjustment (79→75°F) ⭐ RECOMMENDED")
    print("3 = Heater Activation")
    print("4 = Error Code Display (HH)")
    print("5 = Light & Jets Toggle")
    print("6 = Boot Sequence")
    print("─" * 50 + "\n")

def main():
    print_header()
    
    try:
        print(f"🔌 Connecting to {PORT} at {BAUD_RATE} baud...")
        ser = serial.Serial(PORT, BAUD_RATE, timeout=1)
        time.sleep(2)  # Wait for ESP8266 to be ready
        
        print("✓ Connected!\n")
        print_commands()
        
        print("Type commands below (or 'quit' to exit):\n")
        
        # Read any initial output from ESP
        while True:
            try:
                data = ser.readline().decode('utf-8', errors='ignore').strip()
                if data:
                    print(f"[ESP8266] {data}")
            except:
                break
        
        # Interactive command loop
        while True:
            try:
                cmd = input("\n> ").strip()
                
                if cmd.lower() == 'quit':
                    print("\nExiting...")
                    break
                
                if cmd.lower() == 'help':
                    print_commands()
                    continue
                
                if len(cmd) == 0:
                    continue
                
                # Send command to ESP
                ser.write((cmd + "\n").encode())
                print(f"[Sent] {cmd}")
                
                # Read response
                print("\n[Response]")
                response_count = 0
                start_time = time.time()
                
                while time.time() - start_time < 3:  # Wait up to 3 seconds for response
                    try:
                        line = ser.readline().decode('utf-8', errors='ignore').strip()
                        if line:
                            print(f"  {line}")
                            response_count += 1
                    except:
                        time.sleep(0.1)
                
                if response_count == 0:
                    print("  (no response)")
            
            except KeyboardInterrupt:
                print("\n\nExiting...")
                break
            except Exception as e:
                print(f"Error: {e}")
        
        ser.close()
        print("✓ Disconnected")
        
    except serial.SerialException as e:
        print(f"✗ Serial Error: {e}")
        print(f"\nPlease check:")
        print(f"  1. ESP8266 is connected to {PORT}")
        print(f"  2. No other program is using the serial port")
        print(f"  3. The sketch has been uploaded (via Arduino IDE)")
        sys.exit(1)
    except Exception as e:
        print(f"✗ Error: {e}")
        sys.exit(1)

if __name__ == "__main__":
    main()
