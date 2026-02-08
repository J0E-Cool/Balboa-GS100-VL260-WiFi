# Development Guide - Balboa ESP8266

**Last Updated:** 8. Februar 2026  
**Status:** Reorganized & Cleaned Up

---

## 🎯 Project Philosophy

**NO Dev Container** - This is a hardware project with direct USB/Serial access requirements.  
Dev containers add unnecessary complexity for ESP8266 development with minimal benefits.

**Instead:** Clean, reproducible local development environment with documented dependencies.

---

## 🚀 Quick Start

### First Time Setup

```bash
# 1. Clone repository (if not already done)
cd /home/markus/maker-sachen/whirlpool/Balboa-GS100

# 2. Run setup script
./setup.sh

# 3. Check everything is installed
make check

# 4. Run tests
make test

# 5. Build and upload firmware
make upload

# 6. Monitor serial output
make monitor
```

That's it! 🎉

---

## 📁 Project Structure

```
Balboa-GS100/
├── src/                          # Main firmware source code
│   ├── main.cpp                  # Main entry point
│   ├── Balboa_VL260_Interface.*  # Spa controller interface
│   ├── Balboa_TestMode.*         # Test mode for development
│   ├── Balboa_WiFiProvisioning.* # WiFi captive portal
│   ├── Balboa_WebDashboard.*     # HTTP/REST API server
│   ├── hardware_test.cpp         # Hardware test firmware (GPIO tests)
│   └── config.h.example          # Config template (copy to config.h)
│
├── test/                         # Unit tests (C++)
│   ├── test_runner.cpp
│   ├── test_frames.cpp
│   └── test_balboa_interface.cpp
│
├── tools/                        # Development tools (NEW, organized)
│   └── balboa_serial.py          # Unified serial communication tool
│
├── examples/                     # Example sketches
│   ├── Balboa_GS_Read/
│   ├── Blink/
│   └── TestMode_SerialAndWeb/
│
├── docs/                         # Documentation (auto-generated)
├── archive/                      # Deprecated/old code
│
├── Makefile                      # Main build system (USE THIS!)
├── platformio.ini                # PlatformIO configuration
├── requirements.txt              # Python dependencies
├── setup.sh                      # One-time setup script
│
├── README.md                     # Project overview
├── DEVELOPMENT.md                # This file
├── BALBOA_GS100_VL260-FSD.md    # Functional specification
├── IMPLEMENTATION_GUIDE.md       # Implementation guide
├── HARDWARE_TEST_GUIDE.md        # Hardware testing guide
└── DOCUMENTATION_INDEX.md        # All documentation

DEPRECATED (being phased out):
├── run_tests.py                  # → Use: make test-python
├── serial_monitor.py             # → Use: make monitor
├── test_hardware.py              # → Use: make test-quick
├── verify_hardware.py            # → Use: make test-quick
├── get_esp_ip.py                 # → Use: make status
├── upload.sh                     # → Use: make upload
├── simple_hardware_test.sh       # → Use: make hardware-test
└── launch_hardware_test.py       # → Use: make hardware-test
```

---

## 🛠️ Development Workflow

### 1. Make Changes to Code

Edit files in `src/`:
```bash
# Edit main firmware
vim src/main.cpp

# Edit interface
vim src/Balboa_VL260_Interface.cpp
```

### 2. Run Unit Tests

```bash
make test           # C++ unit tests
make test-python    # Hardware tests (requires ESP connected)
```

### 3. Build Firmware

```bash
make build          # Just compile, don't upload
```

### 4. Upload to ESP8266

```bash
make upload         # Build + Upload
```

### 5. Monitor Serial Output

```bash
make monitor        # Interactive monitor
make status         # Get current status
make info           # Get system info
```

---

## 🔧 Common Tasks

### Test GPIO Pins (without Spa Connection)

```bash
make hardware-test
```

This uploads special hardware test firmware that:
- Cycles through all GPIO pins
- Generates test frequencies (1Hz to 1kHz)
- Simulates button presses
- Perfect for oscilloscope verification

### Check System Status

```bash
make check          # Check all dependencies
make status         # Get ESP status via serial
```

### Clean Build

```bash
make clean          # Remove build artifacts
```

### Get Help

```bash
make help           # Show all available commands
make docs           # Show documentation index
```

---

## 🐛 Troubleshooting

### Serial Port Not Found

```bash
# Check if ESP is connected
ls -l /dev/ttyUSB*

# Check permissions
groups | grep dialout

# If not in dialout group:
sudo usermod -a -G dialout $USER
# Then log out and back in
```

### PlatformIO Not Found

```bash
# Install PlatformIO
curl -fsSL https://raw.githubusercontent.com/platformio/platformio-core/master/scripts/get-platformio.py -o get-platformio.py
python3 get-platformio.py
```

### Python Dependencies Missing

```bash
# Install via system package manager (recommended)
sudo apt install python3-serial python3-pytest

# OR install via pip (user install)
pip3 install --user -r requirements.txt
```

### Build Errors

```bash
# Clean and rebuild
make clean
make build

# Check PlatformIO installation
make check
```

---

## 📚 Documentation

### Main Docs
- **README.md** - Start here
- **BALBOA_GS100_VL260-FSD.md** - Complete functional specification
- **IMPLEMENTATION_GUIDE.md** - Step-by-step implementation

### Testing
- **TESTING_FRAMEWORK.md** - Test framework overview
- **HARDWARE_TEST_GUIDE.md** - Oscilloscope testing guide (detailed)
- **HARDWARE_TEST_QUICKSTART.md** - Quick hardware tests

### Deployment
- **WIFI_SETUP.md** - WiFi provisioning guide
- **DEPLOYMENT_REPORT.md** - Current deployment status
- **SESSION_STATE.md** - Development session state

---

## 🔀 Git Workflow

```bash
# Check status
git status

# Stage changes
git add src/main.cpp

# Commit
git commit -m "Feature: Add XYZ functionality"

# Push
git push origin main
```

Ignored files (in .gitignore):
- `src/config.h` - WiFi credentials
- `*.secrets` - Any secret files
- `build/` - Build artifacts
- `.pio/` - PlatformIO cache

---

## 🎯 Development Principles

1. **Hardware First** - Always test on real hardware, not just simulation
2. **Makefile Driven** - Use `make` commands for consistency
3. **Document As You Go** - Update docs when adding features
4. **Test Before Commit** - Run `make test` before committing
5. **Clean Commits** - Atomic, well-described commits

---

## 🔄 Migration from Old Scripts

If you're used to the old scripts:

| Old Command | New Command |
|------------|-------------|
| `python3 run_tests.py` | `make test-python` |
| `python3 serial_monitor.py` | `make monitor` |
| `python3 verify_hardware.py` | `make test-quick` |
| `./upload.sh` | `make upload` |
| `./simple_hardware_test.sh` | `make hardware-test` |
| `python3 get_esp_ip.py` | `make status` |

The old scripts still work but will be removed in future versions.

---

## 📊 Build System

### Environments (platformio.ini)

- **d1_mini** - Production firmware (default)
- **hardware_test** - Hardware testing firmware

```bash
# Upload to specific environment
~/.platformio/penv/bin/pio run -e d1_mini -t upload
~/.platformio/penv/bin/pio run -e hardware_test -t upload

# Or just use Makefile
make upload              # d1_mini (production)
make hardware-test       # hardware_test
```

---

## 💡 Tips & Tricks

### Fast Edit-Upload-Test Cycle

```bash
# Terminal 1: Keep monitor open
make monitor

# Terminal 2: Edit and upload
vim src/main.cpp
make upload
# Monitor in Terminal 1 shows new output immediately
```

### Quick Status Check

```bash
make status | grep -E "temperature|IP"
```

### Serial Commands

When connected via `make monitor`, you can type:

- `STATUS` - Current spa status
- `INFO` - System information
- `HELP` - All available commands
- `FRAME:0x2F3704` - Inject test frame
- `SCENARIO:1` - Run test scenario

---

## 🚀 Next Steps

1. **For New Features:** Edit code → `make test` → `make upload` → test
2. **For Hardware Testing:** `make hardware-test` → use oscilloscope
3. **For Spa Integration:** Connect display pins → `make upload` → `make monitor`

---

**Questions? Check:** `make help` or read the docs with `make docs`
