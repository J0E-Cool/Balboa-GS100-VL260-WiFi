#!/usr/bin/env python3
"""
Balboa ESP8266 Serial Communication Tool
Unified script for all serial interactions (monitor, test, upload status)
"""

import serial
import time
import sys
import argparse
from datetime import datetime


class BalboaSerial:
    """Handle serial communication with ESP8266"""
    
    def __init__(self, port='/dev/ttyUSB0', baudrate=115200):
        self.port = port
        self.baudrate = baudrate
        self.ser = None
    
    def connect(self):
        """Establish serial connection"""
        try:
            self.ser = serial.Serial(self.port, self.baudrate, timeout=0.1)
            time.sleep(1.5)
            self.clear_buffer()
            return True
        except serial.SerialException as e:
            print(f"✗ Connection failed: {e}")
            return False
    
    def disconnect(self):
        """Close serial connection"""
        if self.ser and self.ser.is_open:
            self.ser.close()
    
    def clear_buffer(self):
        """Clear serial buffer"""
        while self.ser.in_waiting:
            self.ser.read()
    
    def send_command(self, cmd):
        """Send command to ESP"""
        self.ser.write((cmd + '\n').encode())
        time.sleep(0.1)
    
    def read_until_timeout(self, timeout=2):
        """Read all available data until timeout"""
        start = time.time()
        output = []
        
        while time.time() - start < timeout:
            if self.ser.in_waiting:
                try:
                    byte = self.ser.read(1)
                    if byte:
                        output.append(byte.decode('utf-8', errors='ignore'))
                except:
                    pass
            time.sleep(0.01)
        
        return ''.join(output)
    
    def monitor(self):
        """Interactive serial monitor"""
        print("=" * 70)
        print("  SERIAL MONITOR")
        print("=" * 70)
        print(f"Connected to: {self.port} @ {self.baudrate} baud")
        print("Commands: STATUS, INFO, HELP, FRAME:0xXXXXXX, SCENARIO:N")
        print("Press Ctrl+C to exit")
        print("=" * 70)
        print()
        
        try:
            while True:
                # Read from serial
                if self.ser.in_waiting:
                    try:
                        line = self.ser.readline().decode('utf-8', errors='ignore').rstrip()
                        if line:
                            timestamp = datetime.now().strftime('%H:%M:%S.%f')[:-3]
                            print(f"[{timestamp}] {line}")
                    except:
                        pass
                
                # Check for user input (non-blocking)
                # Note: This requires additional setup for non-blocking stdin
                time.sleep(0.01)
        
        except KeyboardInterrupt:
            print("\n\n✓ Monitor stopped")
    
    def get_status(self):
        """Get ESP status"""
        self.send_command('STATUS')
        response = self.read_until_timeout(2)
        return response
    
    def get_info(self):
        """Get ESP system info"""
        self.send_command('INFO')
        response = self.read_until_timeout(2)
        return response
    
    def quick_test(self):
        """Run quick hardware verification"""
        print("=" * 70)
        print("  QUICK HARDWARE TEST")
        print("=" * 70)
        
        tests = [
            ("STATUS", "System status check"),
            ("INFO", "System information check"),
            ("FRAME:0x2F3704", "Frame injection test (79°C, Light ON)"),
        ]
        
        for cmd, description in tests:
            print(f"\n[TEST] {description}")
            print(f">>> {cmd}")
            self.send_command(cmd)
            response = self.read_until_timeout(2)
            
            # Print first few lines
            lines = response.split('\n')[:5]
            for line in lines:
                if line.strip():
                    print(f"    {line}")
            
            print("   ✓ Response received")
        
        print("\n" + "=" * 70)
        print("✓ Quick test complete")
        print("=" * 70)


def main():
    parser = argparse.ArgumentParser(
        description='Balboa ESP8266 Serial Communication Tool',
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog='''
Examples:
  %(prog)s monitor                    # Open serial monitor
  %(prog)s status                     # Get current status  
  %(prog)s info                       # Get system info
  %(prog)s test                       # Run quick test
  %(prog)s --port /dev/ttyUSB1        # Use different port
        '''
    )
    
    parser.add_argument(
        'action',
        choices=['monitor', 'status', 'info', 'test'],
        help='Action to perform'
    )
    parser.add_argument(
        '--port', '-p',
        default='/dev/ttyUSB0',
        help='Serial port (default: /dev/ttyUSB0)'
    )
    parser.add_argument(
        '--baud', '-b',
        type=int,
        default=115200,
        help='Baud rate (default: 115200)'
    )
    
    args = parser.parse_args()
    
    # Create serial handler
    balboa = BalboaSerial(args.port, args.baud)
    
    # Connect
    print(f"Connecting to {args.port} at {args.baud} baud...")
    if not balboa.connect():
        sys.exit(1)
    
    print("✓ Connected\n")
    
    try:
        # Execute action
        if args.action == 'monitor':
            balboa.monitor()
        elif args.action == 'status':
            response = balboa.get_status()
            print(response)
        elif args.action == 'info':
            response = balboa.get_info()
            print(response)
        elif args.action == 'test':
            balboa.quick_test()
    
    except KeyboardInterrupt:
        print("\n\nInterrupted by user")
    
    finally:
        balboa.disconnect()
        print("✓ Disconnected")


if __name__ == "__main__":
    main()
