#!/usr/bin/make -f
# Balboa ESP8266 Project Makefile
# Unified build and deployment system

# ============================================================================
# Configuration
# ============================================================================
PROJECT_NAME = Balboa-GS100
PIO = $(HOME)/.platformio/penv/bin/pio
PYTHON = python3
PORT = /dev/ttyUSB0
BAUD = 115200

# Build tools
CXX = g++
CXXFLAGS = -std=c++11 -Wall -Wextra -O2
LDFLAGS = 

# Source files for unit tests
TEST_SRCS = test/test_runner.cpp test/test_frames.cpp test/test_balboa_interface.cpp
TEST_OBJS = $(TEST_SRCS:.cpp=.o)
TEST_BIN = build/test_runner

# ============================================================================
# Main Targets
# ============================================================================
.PHONY: all help setup test clean

all: test

help:
	@echo "╔════════════════════════════════════════════════════════════╗"
	@echo "║  $(PROJECT_NAME) - Makefile Help                         ║"
	@echo "╚════════════════════════════════════════════════════════════╝"
	@echo ""
	@echo "🚀 Setup & Configuration:"
	@echo "  make setup               First-time setup (install dependencies)"
	@echo "  make check               Check if all tools are installed"
	@echo ""
	@echo "🧪 Testing:"
	@echo "  make test                Run C++ unit tests"
	@echo "  make test-python         Run Python test suite (on hardware)"
	@echo "  make test-quick          Quick hardware verification"
	@echo ""
	@echo "🔨 Build & Deploy:"
	@echo "  make build               Build firmware (don't upload)"
	@echo "  make upload              Build and upload firmware to ESP8266"
	@echo "  make clean               Remove build artifacts"
	@echo ""
	@echo "🔍 Monitoring & Debugging:"
	@echo "  make monitor             Open serial monitor"
	@echo "  make status              Get ESP8266 status"
	@echo "  make info                Get ESP8266 system info"
	@echo ""
	@echo "⚡ Hardware Testing (without spa connection):"
	@echo "  make hardware-test       Upload and run hardware test firmware"
	@echo ""
	@echo "📚 Documentation:"
	@echo "  make docs                Show documentation index"
	@echo ""
	@echo "Common workflows:"
	@echo "  1. Initial setup:        make setup"
	@echo "  2. Run tests:            make test"
	@echo "  3. Deploy to ESP:        make upload"
	@echo "  4. Monitor output:       make monitor"

setup:
	@echo "Running setup script..."
	@./setup.sh

# ============================================================================
# Testing Targets
# ============================================================================
test: $(TEST_BIN)
	@echo "Running C++ unit tests..."
	@./$(TEST_BIN)

$(TEST_BIN): $(TEST_OBJS)
	@mkdir -p build
	@$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)
	@echo "✓ Built: $@"

%.o: %.cpp
	@$(CXX) $(CXXFLAGS) -c $< -o $@
	@echo "✓ Compiled: $<"

test-python:
	@echo "Running Python test suite..."
	@$(PYTHON) run_tests.py

test-quick:
	@echo "Running quick hardware test..."
	@$(PYTHON) tools/balboa_serial.py test

# ============================================================================
# Build Targets
# ============================================================================
build:
	@echo "Building firmware..."
	@$(PIO) run --environment d1_mini

upload: build
	@echo "Uploading firmware to $(PORT)..."
	@$(PIO) run --target upload --environment d1_mini

clean:
	@rm -rf build/ .pio/
	@rm -f $(TEST_OBJS)
	@echo "✓ Cleaned build artifacts"

# ============================================================================
# Serial Communication
# ============================================================================
monitor:
	@echo "Opening serial monitor on $(PORT) @ $(BAUD) baud..."
	@echo "Press Ctrl+C to exit"
	@$(PYTHON) tools/balboa_serial.py monitor --port $(PORT) --baud $(BAUD)

status:
	@$(PYTHON) tools/balboa_serial.py status --port $(PORT)

info:
	@$(PYTHON) tools/balboa_serial.py info --port $(PORT)

# ============================================================================
# Hardware Testing (without Spa connection)
# ============================================================================
hardware-test:
	@echo "╔════════════════════════════════════════════════════════════╗"
	@echo "║  Hardware Test Mode                                       ║"
	@echo "╚════════════════════════════════════════════════════════════╝"
	@echo ""
	@echo "This will upload hardware test firmware and run tests."
	@echo "Use this to verify GPIO pins WITHOUT spa connection."
	@echo ""
	@echo "Uploading hardware test firmware..."
	@$(PIO) run --target upload --environment hardware_test
	@echo ""
	@echo "Opening serial monitor..."
	@sleep 2
	@$(PYTHON) tools/balboa_serial.py monitor --port $(PORT)

# ============================================================================
# Documentation
# ============================================================================
docs:
	@echo "📚 Documentation Index:"
	@echo ""
	@echo "Main Documentation:"
	@echo "  README.md                     - Project overview"
	@echo "  BALBOA_GS100_VL260-FSD.md    - Functional specification"
	@echo ""
	@echo "Setup & Installation:"
	@echo "  IMPLEMENTATION_GUIDE.md       - Complete implementation guide"
	@echo "  WIFI_SETUP.md                 - WiFi provisioning setup"
	@echo ""
	@echo "Testing:"
	@echo "  TESTING_FRAMEWORK.md          - Test framework documentation"
	@echo "  HARDWARE_TEST_GUIDE.md        - Hardware test with oscilloscope"
	@echo "  HARDWARE_TEST_QUICKSTART.md   - Quick hardware test guide"
	@echo ""
	@echo "Deployment:"
	@echo "  DEPLOYMENT_REPORT.md          - Deployment status"
	@echo "  SESSION_STATE.md              - Current session state"
	@echo ""
	@cat DOCUMENTATION_INDEX.md 2>/dev/null || true

# ============================================================================
# System Check
# ============================================================================
check:
	@echo "Checking system dependencies..."
	@echo ""
	@echo -n "Python3: "
	@which python3 && python3 --version || echo "✗ NOT FOUND"
	@echo -n "PlatformIO: "
	@test -f $(PIO) && $(PIO) --version || echo "✗ NOT FOUND at $(PIO)"
	@echo -n "Serial port: "
	@test -e $(PORT) && ls -l $(PORT) || echo "✗ NOT FOUND (ESP8266 not connected?)"
	@echo -n "Pyserial: "
	@$(PYTHON) -c "import serial; print('✓ version', serial.VERSION)" 2>/dev/null || echo "✗ NOT INSTALLED"
	@echo ""
	@echo "If any dependencies are missing, run: make setup"
