#!/usr/bin/env python3
"""
Quick Hardware Test Launcher
Uploads hardware test firmware and monitors serial output
"""

import serial
import time
import subprocess
import sys
import os

def run_command(cmd, show_output=True):
    """Run shell command and return output"""
    print(f">>> {cmd}")
    result = subprocess.run(cmd, shell=True, capture_output=True, text=True)
    
    if show_output:
        if result.stdout:
            print(result.stdout)
        if result.stderr:
            print(result.stderr, file=sys.stderr)
    
    return result.returncode == 0

def check_serial_port():
    """Check if serial port is available"""
    port = '/dev/ttyUSB0'
    if not os.path.exists(port):
        print(f"❌ Error: Serial port {port} not found")
        print("   Please check USB connection")
        return False
    return True

def upload_hardware_test():
    """Upload hardware test firmware"""
    print("\n" + "=" * 70)
    print("  HARDWARE TEST FIRMWARE UPLOAD")
    print("=" * 70 + "\n")
    
    # Check if we're in the right directory
    if not os.path.exists('platformio.ini'):
        print("❌ Error: Not in project directory")
        print("   Please run from: /home/markus/maker-sachen/whirlpool/Balboa-GS100")
        return False
    
    # Check serial port
    if not check_serial_port():
        return False
    
    print("Building hardware test firmware...")
    print("This will compile ONLY hardware_test.cpp\n")
    
    # Upload using platformio with hardware_test environment
    cmd = 'pio run -e hardware_test -t upload'
    
    if not run_command(cmd):
        print("\n❌ Upload failed!")
        return False
    
    print("\n✅ Hardware test firmware uploaded successfully!")
    return True

def monitor_serial(duration=None):
    """Monitor serial output"""
    print("\n" + "=" * 70)
    print("  SERIAL MONITOR")
    print("=" * 70)
    print("Press Ctrl+C to stop\n")
    
    try:
        ser = serial.Serial('/dev/ttyUSB0', 115200, timeout=0.1)
        time.sleep(1)
        
        # Send initial HELP command
        time.sleep(0.5)
        ser.write(b'STATUS\n')
        
        start_time = time.time()
        
        while True:
            if ser.in_waiting:
                try:
                    line = ser.readline().decode('utf-8', errors='ignore').rstrip()
                    if line:
                        print(line)
                except:
                    pass
            
            # Check duration
            if duration and (time.time() - start_time) > duration:
                break
            
            time.sleep(0.01)
    
    except KeyboardInterrupt:
        print("\n\n✓ Monitoring stopped by user")
    except Exception as e:
        print(f"\n❌ Error: {e}")
    finally:
        if 'ser' in locals():
            ser.close()

def send_test_command(cmd):
    """Send a single command and show response"""
    try:
        ser = serial.Serial('/dev/ttyUSB0', 115200, timeout=0.1)
        time.sleep(0.2)
        
        # Clear buffer
        while ser.in_waiting:
            ser.read()
        
        # Send command
        print(f"\n>>> Sending: {cmd}")
        ser.write((cmd + '\n').encode())
        time.sleep(0.5)
        
        # Read response
        response = []
        start = time.time()
        while time.time() - start < 2:
            if ser.in_waiting:
                try:
                    line = ser.readline().decode('utf-8', errors='ignore').rstrip()
                    if line:
                        print(line)
                        response.append(line)
                except:
                    pass
            time.sleep(0.01)
        
        ser.close()
        return response
    
    except Exception as e:
        print(f"❌ Error: {e}")
        return []

def interactive_menu():
    """Show interactive menu"""
    while True:
        print("\n" + "=" * 70)
        print("  HARDWARE TEST MENU")
        print("=" * 70)
        print("1. Upload hardware test firmware")
        print("2. Monitor serial output")
        print("3. Send STATUS command")
        print("4. Send INFO command")
        print("5. Jump to test mode (1-7)")
        print("6. Run full test cycle (70 seconds)")
        print("7. Restore normal firmware")
        print("Q. Quit")
        print()
        
        choice = input("Select option: ").strip().upper()
        
        if choice == '1':
            upload_hardware_test()
        
        elif choice == '2':
            monitor_serial()
        
        elif choice == '3':
            send_test_command('STATUS')
        
        elif choice == '4':
            send_test_command('INFO')
        
        elif choice == '5':
            mode = input("Enter test mode (1-7): ").strip()
            if mode in '1234567':
                send_test_command(mode)
                print("\n✓ Test mode changed. Use option 2 to monitor.")
            else:
                print("❌ Invalid mode")
        
        elif choice == '6':
            print("\nRunning full test cycle (70 seconds)...")
            print("All 7 modes, 10 seconds each")
            send_test_command('RESTART')
            monitor_serial(duration=72)
        
        elif choice == '7':
            print("\nRestoring normal firmware...")
            if run_command('pio run -t upload'):
                print("✅ Normal firmware restored")
            else:
                print("❌ Upload failed")
        
        elif choice == 'Q':
            print("\nGoodbye!")
            break
        
        else:
            print("❌ Invalid option")

def main():
    """Main entry point"""
    print("""
╔════════════════════════════════════════════════════════════════════╗
║                                                                    ║
║       BALBOA ESP8266 HARDWARE TEST LAUNCHER                        ║
║                                                                    ║
║  Purpose: Test ESP8266 circuit without spa display connection     ║
║  Method: Automated GPIO tests with oscilloscope/logic analyzer    ║
║                                                                    ║
╚════════════════════════════════════════════════════════════════════╝
    """)
    
    # Check if running from correct directory
    if not os.path.exists('platformio.ini'):
        print("❌ Error: Must run from project root directory")
        print("   cd /home/markus/maker-sachen/whirlpool/Balboa-GS100")
        return 1
    
    # Parse command line arguments
    if len(sys.argv) > 1:
        cmd = sys.argv[1].lower()
        
        if cmd == 'upload':
            return 0 if upload_hardware_test() else 1
        
        elif cmd == 'monitor':
            monitor_serial()
            return 0
        
        elif cmd == 'status':
            send_test_command('STATUS')
            return 0
        
        elif cmd == 'info':
            send_test_command('INFO')
            return 0
        
        elif cmd == 'full':
            send_test_command('RESTART')
            monitor_serial(duration=72)
            return 0
        
        elif cmd == 'restore':
            return 0 if run_command('pio run -t upload') else 1
        
        else:
            print(f"Unknown command: {cmd}")
            print("\nUsage:")
            print("  ./launch_hardware_test.py          - Interactive menu")
            print("  ./launch_hardware_test.py upload   - Upload test firmware")
            print("  ./launch_hardware_test.py monitor  - Monitor serial output")
            print("  ./launch_hardware_test.py status   - Get current status")
            print("  ./launch_hardware_test.py info     - Get system info")
            print("  ./launch_hardware_test.py full     - Run full 70s test cycle")
            print("  ./launch_hardware_test.py restore  - Restore normal firmware")
            return 1
    
    else:
        # Interactive mode
        interactive_menu()
        return 0

if __name__ == '__main__':
    sys.exit(main())
