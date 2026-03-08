#!/bin/bash
# Quick Recovery Script
# Run this after VS Code reload to continue where we left off

echo "╔════════════════════════════════════════════════════════════╗"
echo "║  Session Recovery - Hardware Test Mode                   ║"
echo "╚════════════════════════════════════════════════════════════╝"
echo ""

# Step 1: Check PlatformIO
echo "Step 1/3: Checking PlatformIO installation..."
if command -v pio &> /dev/null; then
    pio --version
    echo "✓ PlatformIO CLI available"
else
    echo "⚠️  PlatformIO CLI not in PATH (OK, using VS Code extension)"
fi
echo ""

# Step 2: Check Serial Port
echo "Step 2/3: Checking ESP8266 connection..."
if [ -e /dev/ttyUSB0 ]; then
    ls -l /dev/ttyUSB0
    echo "✓ ESP8266 connected"
else
    echo "✗ ESP8266 not found at /dev/ttyUSB0"
    exit 1
fi
echo ""

# Step 3: Instructions
echo "Step 3/3: Next steps"
echo ""
echo "Current Problem:"
echo "  → ESP8266 in boot-loop (firmware crashes)"
echo "  → Serial shows garbled text"
echo ""
echo "Solution:"
echo "  → Flash hardware-test firmware (no spa dependencies)"
echo ""
echo "How to flash (choose ONE):"
echo ""
echo "Option A - Makefile (if PlatformIO CLI works):"
echo "  make hardware-test"
echo ""
echo "Option B - VS Code PlatformIO Extension (RECOMMENDED):"
echo "  1. Look at bottom status bar in VS Code"
echo "  2. Click the Upload button (→) or 'PlatformIO: Upload'"
echo "  3. Select environment: hardware_test"
echo "  4. Wait for upload to complete"
echo ""
echo "Option C - VS Code PlatformIO Tasks:"
echo "  1. Click PlatformIO icon in left sidebar"
echo "  2. Expand: PROJECT TASKS → hardware_test"
echo "  3. Click: Upload"
echo ""
echo "After successful upload:"
echo "  make monitor"

echo ""
echo "═══════════════════════════════════════════════════════════"
echo "Read SESSION_CURRENT.md for complete context"
echo "═══════════════════════════════════════════════════════════"
