#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")"
if ! command -v arduino-cli >/dev/null; then
    echo 'Falta Arduino CLI. En CachyOS ejecuta sudo pacman -S --needed arduino-cli' >&2
    exit 1
fi
indice=https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core update-index --additional-urls "$indice"
arduino-cli core install esp32:esp32@3.3.13 --additional-urls "$indice"
arduino-cli lib update-index
arduino-cli lib install "Adafruit Unified Sensor@1.2.0" "DHT sensor library@1.4.7"
arduino-cli compile --fqbn esp32:esp32:esp32 PruebaDHT11
