#!/bin/bash
# Balboa ESP8266 Project Setup Script
# Run this once to set up your development environment

set -e

echo "╔════════════════════════════════════════════════════════════╗"
echo "║  Balboa ESP8266 - Development Environment Setup          ║"
echo "╚════════════════════════════════════════════════════════════╝"
echo ""

# Check OS
if [[ "$OSTYPE" != "linux-gnu"* ]]; then
    echo "⚠️  Warning: This script is optimized for Linux"
    echo "   You may need to adjust some commands for your OS"
    echo ""
fi

# Step 1: Python dependencies
echo "📦 Step 1/3: Installing Python dependencies..."
if command -v pip3 &> /dev/null; then
    # Try user install first (no sudo needed)
    if pip3 install --user -r requirements.txt 2>/dev/null; then
        echo "   ✓ Python packages installed (user)"
    else
        # Fallback to system package
        echo "   ⚠️  pip install failed, trying system packages..."
        sudo apt-get update
        sudo apt-get install -y python3-serial python3-pytest
        echo "   ✓ Python packages installed (system)"
    fi
else
    echo "   ✗ pip3 not found, installing system packages..."
    sudo apt-get update
    sudo apt-get install -y python3-pip python3-serial python3-pytest
fi

# Step 2: PlatformIO check
echo ""
echo "🔧 Step 2/3: Checking PlatformIO installation..."
if [[ -f "$HOME/.platformio/penv/bin/pio" ]]; then
    echo "   ✓ PlatformIO found at: $HOME/.platformio/penv/bin/pio"
    PIO_PATH="$HOME/.platformio/penv/bin/pio"
else
    echo "   ⚠️  PlatformIO not found in standard location"
    echo "   Please install PlatformIO:"
    echo "   curl -fsSL https://raw.githubusercontent.com/platformio/platformio-core/master/scripts/get-platformio.py -o get-platformio.py"
    echo "   python3 get-platformio.py"
    PIO_PATH="pio"
fi

# Step 3: Serial port permissions
echo ""
echo "🔌 Step 3/3: Setting up serial port permissions..."
if [[ -e "/dev/ttyUSB0" ]]; then
    if groups | grep -q dialout; then
        echo "   ✓ User already in 'dialout' group"
    else
        echo "   ⚠️  Adding user to 'dialout' group..."
        sudo usermod -a -G dialout $USER
        echo "   ✓ Added to dialout group"
        echo "   ⚠️  You need to LOG OUT and back in for this to take effect!"
    fi
else
    echo "   ℹ️  ESP8266 not connected (/dev/ttyUSB0 not found)"
    echo "   Connect ESP8266 and re-check with: ls -l /dev/ttyUSB*"
fi

# Step 4: Create config.h from example if not exists
echo ""
echo "⚙️  Step 4/3: Configuration file..."
if [[ ! -f "src/config.h" ]]; then
    if [[ -f "src/config.h.example" ]]; then
        cp src/config.h.example src/config.h
        echo "   ✓ Created src/config.h from example"
        echo "   ⚠️  EDIT src/config.h with your WiFi credentials!"
    else
        echo "   ⚠️  No config.h.example found"
    fi
else
    echo "   ✓ src/config.h already exists"
fi

# Summary
echo ""
echo "╔════════════════════════════════════════════════════════════╗"
echo "║  ✓ Setup Complete!                                        ║"
echo "╚════════════════════════════════════════════════════════════╝"
echo ""
echo "Next steps:"
echo "  1. make help              # Show all available commands"
echo "  2. make test              # Run unit tests"
echo "  3. make build             # Build firmware"
echo "  4. make upload            # Upload to ESP8266"
echo "  5. make monitor           # Open serial monitor"
echo ""
echo "For hardware testing without spa connection:"
echo "  make hardware-test        # Complete hardware test cycle"
echo ""
