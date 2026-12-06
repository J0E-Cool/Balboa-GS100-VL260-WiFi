#!/usr/bin/env bash

set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ENVIRONMENT="${1:-d1_mini}"
HOST="${2:-balboa-gs100.local}"
CONFIG_FILE="$ROOT_DIR/src/config.h"
PLATFORMIO="$HOME/.platformio/penv/bin/platformio"
ESPOTA="$HOME/.platformio/packages/framework-arduinoespressif8266/tools/espota.py"

if [[ "$ENVIRONMENT" == "test_d1_mini" && "$#" -lt 2 ]]; then
    HOST="balboa-gs100-test.local"
fi

if [[ ! -f "$CONFIG_FILE" ]]; then
    echo "Missing $CONFIG_FILE. Copy src/config.h.example first." >&2
    exit 1
fi

OTA_PASSWORD=$(sed -n 's/^[[:space:]]*#define[[:space:]]\+OTA_PASSWORD[[:space:]]\+"\([^"]*\)".*/\1/p' "$CONFIG_FILE" | tail -n 1)
if [[ -z "$OTA_PASSWORD" || "$OTA_PASSWORD" == "CHANGE_ME_BEFORE_OTA" ]]; then
    echo "Set a private OTA_PASSWORD in src/config.h." >&2
    exit 1
fi

if [[ "$HOST" == *.local ]]; then
    RESOLVED_HOST=$(avahi-resolve-host-name "$HOST" 2>/dev/null | awk '{print $2}')
    if [[ -z "$RESOLVED_HOST" ]]; then
        echo "Could not resolve $HOST. Pass an IP address as the second argument." >&2
        exit 1
    fi
    HOST="$RESOLVED_HOST"
fi

cd "$ROOT_DIR"
"$PLATFORMIO" run -e "$ENVIRONMENT"

"$HOME/.platformio/penv/bin/python" "$ESPOTA" \
    -i "$HOST" \
    -a "$OTA_PASSWORD" \
    -f ".pio/build/$ENVIRONMENT/firmware.bin"
