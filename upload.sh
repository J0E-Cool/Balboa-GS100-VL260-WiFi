#!/bin/bash

# Balboa ESP8266 Test Mode Upload Script
# Uploads compiled firmware to ESP8266 via USB

set -e

PROJECT_DIR="/home/markus/maker-sachen/whirlpool/Balboa-GS100"
SKETCH_DIR="$PROJECT_DIR/examples/TestMode_SerialAndWeb"
SKETCH_FILE="$SKETCH_DIR/TestMode_SerialAndWeb.ino"
PORT="/dev/ttyUSB0"
BAUD_RATE=115200

echo "╔════════════════════════════════════════╗"
echo "║  Balboa ESP8266 Upload Script         ║"
echo "╚════════════════════════════════════════╝"
echo ""

# Step 1: Check prerequisites
echo "✓ Checking prerequisites..."
if [ ! -f "$SKETCH_FILE" ]; then
    echo "✗ Sketch not found: $SKETCH_FILE"
    exit 1
fi

if [ ! -e "$PORT" ]; then
    echo "✗ ESP8266 not found on $PORT"
    exit 1
fi

echo "  ✓ Sketch found: $SKETCH_FILE"
echo "  ✓ ESP8266 detected on: $PORT"
echo ""

# Step 2: Compile sketch
echo "📦 Step 1/3: Compiling sketch..."
echo "  (This requires Arduino IDE CLI or similar)"
echo ""

# Since we don't have Arduino CLI, we'll provide instructions
echo "⚠️  MANUAL COMPILATION REQUIRED"
echo ""
echo "Please follow these steps:"
echo ""
echo "1. Open Arduino IDE"
echo "2. Go to: File > Open"
echo "3. Navigate to: $SKETCH_FILE"
echo "4. Select Board: Tools > Board > WeMos D1 mini"
echo "5. Select Port: Tools > Port > /dev/ttyUSB0"
echo "6. Click: Sketch > Upload"
echo ""
echo "After upload is complete, the Serial Monitor will open."
echo ""
echo "═══════════════════════════════════════════════════════"
echo ""
echo "Once uploaded, you can test with Serial commands:"
echo ""
echo "  HELP       - Show all commands"
echo "  SCENARIO:1 - Normal operation (79°F, Light ON)"
echo "  SCENARIO:2 - Temperature adjustment (79→75°F) ⭐"
echo "  SCENARIO:3 - Heater activation"
echo "  SCENARIO:4 - Error code display (HH)"
echo "  SCENARIO:5 - Light & Jets toggle"
echo "  SCENARIO:6 - Boot sequence"
echo "  STATUS     - Show test status"
echo "  INFO       - Show last frame details"
echo ""
echo "═══════════════════════════════════════════════════════"
