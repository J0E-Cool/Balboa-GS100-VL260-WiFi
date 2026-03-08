#!/bin/bash
# Automatischer Button-Test für Oszilloskop-Messungen
# Triggert alle Buttons nacheinander mit Pause

ESP_IP="192.168.178.195"

echo "=========================================="
echo "  OSZILLOSKOP BUTTON TEST"
echo "=========================================="
echo
echo "Dieser Test triggert alle Buttons automatisch."
echo "Du kannst jeden einzelnen Pin am Oszilloskop messen."
echo
echo "Pin-Belegung:"
echo "  WARM  → D7 (GPIO13)"
echo "  COOL  → D8 (GPIO15)"
echo "  LIGHT → D1 (GPIO5)"
echo "  JETS  → D2 (GPIO4)"
echo
echo "Oszilloskop Einstellungen:"
echo "  Zeitbasis: 50 ms/Div"
echo "  Volt/Div: 1V"
echo "  Trigger: Fallende Flanke bei 1.5V"
echo "  Erwartung: 120ms LOW-Puls"
echo
echo "=========================================="
echo

read -p "Bereit? Drücke ENTER um zu starten..."
echo

# Endlosschleife - teste alle Buttons nacheinander
counter=1
while true; do
    echo "=== Durchlauf #$counter ==="
    
    echo -n "→ WARM (D7) ... "
    curl -s -X POST http://${ESP_IP}/api/button/warm > /dev/null && echo "✓"
    sleep 2
    
    echo -n "→ COOL (D8) ... "
    curl -s -X POST http://${ESP_IP}/api/button/cool > /dev/null && echo "✓"
    sleep 2
    
    echo -n "→ LIGHT (D1) ... "
    curl -s -X POST http://${ESP_IP}/api/button/light > /dev/null && echo "✓"
    sleep 2
    
    echo -n "→ JETS (D2) ... "
    curl -s -X POST http://${ESP_IP}/api/button/jets > /dev/null && echo "✓"
    sleep 2
    
    echo
    counter=$((counter + 1))
    
    # Nach 5 Durchläufen fragen ob weiter
    if [ $((counter % 5)) -eq 0 ]; then
        echo
        read -p "Weiter testen? (j/n): " continue
        if [ "$continue" != "j" ] && [ "$continue" != "J" ]; then
            echo "Test beendet."
            exit 0
        fi
        echo
    fi
done
