#!/bin/bash
# Test GPIO pins by triggering buttons via HTTP
# This helps you see the signal on oscilloscope

ESP_IP="192.168.178.195"

echo "=========================================="
echo "  GPIO PIN TEST via HTTP"
echo "=========================================="
echo
echo "Connect oscilloscope to the pin you want to test:"
echo "  WARM  → Pin D1 (GPIO5)"
echo "  COOL  → Pin D2 (GPIO4)"
echo "  LIGHT → Pin D4 (GPIO2)"
echo "  JETS  → Pin D3 (GPIO0)"
echo
echo "Oscilloscope settings:"
echo "  Timebase: 50 ms/Div"
echo "  Trigger: Falling Edge at 1.5V"
echo "  Voltage: 1V/Div"
echo
echo "Select button to test:"
echo "  1 - WARM  (D1)"
echo "  2 - COOL  (D2)"
echo "  3 - LIGHT (D4)"
echo "  4 - JETS  (D3)"
echo "  5 - All buttons (sequence)"
echo

read -p "Your choice (1-5): " choice

case $choice in
    1)
        echo
        echo "→ Testing WARM button (D1) - 10 pulses..."
        for i in {1..10}; do
            echo "  Pulse $i/10"
            curl -s -X POST http://${ESP_IP}/api/button/warm > /dev/null
            sleep 0.5
        done
        ;;
    2)
        echo
        echo "→ Testing COOL button (D2) - 10 pulses..."
        for i in {1..10}; do
            echo "  Pulse $i/10"
            curl -s -X POST http://${ESP_IP}/api/button/cool > /dev/null
            sleep 0.5
        done
        ;;
    3)
        echo
        echo "→ Testing LIGHT button (D4) - 10 pulses..."
        for i in {1..10}; do
            echo "  Pulse $i/10"
            curl -s -X POST http://${ESP_IP}/api/button/light > /dev/null
            sleep 0.5
        done
        ;;
    4)
        echo
        echo "→ Testing JETS button (D3) - 10 pulses..."
        for i in {1..10}; do
            echo "  Pulse $i/10"
            curl -s -X POST http://${ESP_IP}/api/button/jets > /dev/null
            sleep 0.5
        done
        ;;
    5)
        echo
        echo "→ Testing ALL buttons in sequence..."
        echo "  WARM (D1)..."
        curl -s -X POST http://${ESP_IP}/api/button/warm > /dev/null
        sleep 1
        echo "  COOL (D2)..."
        curl -s -X POST http://${ESP_IP}/api/button/cool > /dev/null
        sleep 1
        echo "  LIGHT (D4)..."
        curl -s -X POST http://${ESP_IP}/api/button/light > /dev/null
        sleep 1
        echo "  JETS (D3)..."
        curl -s -X POST http://${ESP_IP}/api/button/jets > /dev/null
        ;;
    *)
        echo "Invalid choice!"
        exit 1
        ;;
esac

echo
echo "✓ Test complete!"
echo "Did you see the pulses on the oscilloscope?"
echo
