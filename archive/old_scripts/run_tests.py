#!/usr/bin/env python3
"""
Balboa ESP8266 Automated Testing Suite
Tests all 6 scenarios and validates system functionality
"""

import serial
import time
import sys
import json
from datetime import datetime

class BalboaTestSuite:
    def __init__(self, port='/dev/ttyUSB0', baudrate=115200):
        self.port = port
        self.baudrate = baudrate
        self.ser = None
        self.test_results = []
        self.total_tests = 0
        self.passed_tests = 0
        self.failed_tests = 0
        
    def connect(self):
        """Establish serial connection"""
        try:
            self.ser = serial.Serial(self.port, self.baudrate, timeout=0.1)
            time.sleep(1.5)
            # Clear buffer
            self.read_until_timeout(0.3)
            print(f"✓ Connected to {self.port} at {self.baudrate} baud")
            return True
        except serial.SerialException as e:
            print(f"✗ Connection failed: {e}")
            return False
    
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
    
    def test_scenario(self, scenario_num, expected_patterns=None):
        """Test a specific scenario"""
        self.total_tests += 1
        test_name = f"SCENARIO:{scenario_num}"
        
        print(f"\n{'='*70}")
        print(f"TEST {self.total_tests}: {test_name}")
        print('='*70)
        
        self.send_command(test_name)
        response = self.read_until_timeout(5)
        
        # Verify response contains expected content
        success = True
        checks = {
            'Command echo': test_name in response,
            'TEST marker': '[TEST]' in response,
            'Frames injected': '[FRAME INJECTED]' in response or '[#' in response,
        }
        
        if expected_patterns:
            for pattern, expected in expected_patterns.items():
                found = pattern in response
                checks[f"Contains '{pattern}'"] = found == expected
        
        # Print results
        for check, result in checks.items():
            status = "✓" if result else "✗"
            print(f"  {status} {check}")
            if not result:
                success = False
        
        # Print sample output
        print("\n  Output snippet:")
        lines = response.split('\n')[:10]
        for line in lines:
            if line.strip():
                print(f"    {line[:70]}")
        
        if success:
            self.passed_tests += 1
            print("\n  ✓ PASSED")
        else:
            self.failed_tests += 1
            print("\n  ✗ FAILED")
        
        self.test_results.append({
            'test': test_name,
            'passed': success,
            'output_lines': len(response.split('\n'))
        })
        
        time.sleep(0.5)
        return success
    
    def test_frame_injection(self, frame_hex, description=""):
        """Test direct frame injection"""
        self.total_tests += 1
        test_name = f"FRAME:{frame_hex}"
        
        print(f"\n{'='*70}")
        print(f"TEST {self.total_tests}: Frame Injection - {description}")
        print('='*70)
        
        self.send_command(test_name)
        response = self.read_until_timeout(2)
        
        success = (
            test_name in response and
            ('Injected' in response or 'FRAME INJECTED' in response)
        )
        
        print(f"  {'✓' if success else '✗'} Command: {test_name}")
        print(f"  {'✓' if success else '✗'} Response: Frame accepted")
        print(f"  Response: {response.split(chr(10))[0][:60]}")
        
        if success:
            self.passed_tests += 1
            print("\n  ✓ PASSED")
        else:
            self.failed_tests += 1
            print("\n  ✗ FAILED")
        
        self.test_results.append({
            'test': test_name,
            'passed': success,
            'description': description
        })
        
        return success
    
    def test_status_command(self):
        """Test STATUS command"""
        self.total_tests += 1
        print(f"\n{'='*70}")
        print(f"TEST {self.total_tests}: STATUS Command")
        print('='*70)
        
        self.send_command("STATUS")
        response = self.read_until_timeout(2)
        
        success = (
            'STATUS' in response and
            'Frames' in response
        )
        
        print("  Output:")
        for line in response.split('\n')[:8]:
            if line.strip():
                print(f"    {line}")
        
        if success:
            self.passed_tests += 1
            print("\n  ✓ PASSED")
        else:
            self.failed_tests += 1
            print("\n  ✗ FAILED")
        
        self.test_results.append({
            'test': 'STATUS',
            'passed': success
        })
        
        return success
    
    def test_help_command(self):
        """Test HELP command"""
        self.total_tests += 1
        print(f"\n{'='*70}")
        print(f"TEST {self.total_tests}: HELP Command")
        print('='*70)
        
        self.send_command("HELP")
        response = self.read_until_timeout(2)
        
        success = (
            'HELP' in response and
            ('SCENARIO' in response or 'FRAME' in response)
        )
        
        print("  Output snippet:")
        for line in response.split('\n')[:10]:
            if line.strip():
                print(f"    {line[:70]}")
        
        if success:
            self.passed_tests += 1
            print("\n  ✓ PASSED")
        else:
            self.failed_tests += 1
            print("\n  ✗ FAILED")
        
        self.test_results.append({
            'test': 'HELP',
            'passed': success
        })
        
        return success
    
    def print_summary(self):
        """Print test summary"""
        print(f"\n{'='*70}")
        print("TEST SUMMARY")
        print('='*70)
        print(f"Total Tests:    {self.total_tests}")
        print(f"Passed:         {self.passed_tests} ✓")
        print(f"Failed:         {self.failed_tests} ✗")
        print(f"Success Rate:   {100 * self.passed_tests / self.total_tests:.1f}%")
        print('='*70)
        
        if self.failed_tests == 0:
            print("\n✓ ALL TESTS PASSED!")
            return True
        else:
            print(f"\n✗ {self.failed_tests} test(s) failed")
            return False
    
    def save_results(self, filename='test_results.json'):
        """Save test results to file"""
        results = {
            'timestamp': datetime.now().isoformat(),
            'total_tests': self.total_tests,
            'passed': self.passed_tests,
            'failed': self.failed_tests,
            'success_rate': 100 * self.passed_tests / self.total_tests,
            'test_results': self.test_results
        }
        
        with open(filename, 'w') as f:
            json.dump(results, f, indent=2)
        
        print(f"\n✓ Results saved to {filename}")
    
    def run_full_test_suite(self):
        """Run complete test suite"""
        print("\n" + "="*70)
        print("  BALBOA ESP8266 AUTOMATED TEST SUITE")
        print("="*70)
        
        if not self.connect():
            return False
        
        # Test system commands
        print("\n[PHASE 1: System Commands]")
        self.test_help_command()
        self.test_status_command()
        
        # Test frame injection
        print("\n[PHASE 2: Frame Injection]")
        self.test_frame_injection("0x2F3704", "79°C with Light ON")
        self.test_frame_injection("0x2D3704", "77°C with Light ON")
        self.test_frame_injection("0x3D3704", "93°C with Light ON")
        
        # Test all scenarios
        print("\n[PHASE 3: Test Scenarios]")
        self.test_scenario(1, {'Running scenario': True})
        self.test_scenario(2, {'Running scenario': True})
        self.test_scenario(3, {'Running scenario': True})
        self.test_scenario(4, {'Running scenario': True})
        self.test_scenario(5, {'Running scenario': True})
        self.test_scenario(6, {'Running scenario': True})
        
        # Print summary
        self.print_summary()
        self.save_results()
        
        self.ser.close()
        return self.failed_tests == 0

def main():
    try:
        suite = BalboaTestSuite()
        success = suite.run_full_test_suite()
        sys.exit(0 if success else 1)
    except KeyboardInterrupt:
        print("\n\n✗ Test interrupted by user")
        sys.exit(1)
    except Exception as e:
        print(f"\n✗ Error: {e}")
        import traceback
        traceback.print_exc()
        sys.exit(1)

if __name__ == "__main__":
    main()
