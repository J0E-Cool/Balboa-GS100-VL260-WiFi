#!/bin/bash
# Simple Hardware Test - Direkte Serial-Kommunikation
# Nutzt die bereits geflashte Firmware mit TestMode

PORT="/dev/ttyUSB0"
BAUD="115200"

echo "=========================================="
echo "  BALBOA ESP8266 HARDWARE TEST"
echo "=========================================="
echo ""
echo "Öffne Serial Monitor..."
echo "Drücke Ctrl+C zum Beenden"
echo ""
echo "Verfügbare Kommandos:"
echo "  STATUS    - Zeigt Pin-Zustände"
echo "  INFO      - Zeigt System-Info"
echo "  HELP      - Zeigt alle Kommandos"
echo "  FRAME:0xXXXXXX - Injiziert Test-Frame"
echo ""
echo "=========================================="
echo ""

# Direkte Verbindung mit screen (einfacher als Python)
if command -v screen &> /dev/null; then
    screen $PORT $BAUD
elif command -v minicom &> /dev/null; then
    minicom -D $PORT -b $BAUD
else
    echo "Installiere screen oder minicom:"
    echo "  sudo apt install screen"
    echo ""
    echo "Oder nutze Python:"
    echo "  python3 -m serial.tools.miniterm $PORT $BAUD"
fi
