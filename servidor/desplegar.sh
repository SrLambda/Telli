#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
ip_servidor="${MQTT_BIND:?Falta la variable MQTT_BIND en production}"
[[ $ip_servidor =~ ^([0-9]{1,3}\.){3}[0-9]{1,3}$ ]] || { echo "MQTT_BIND debe ser una IPv4 sin prefijo." >&2; exit 1; }
destino="$HOME/telli-produccion"

if ! ip -4 -o addr show | awk '{print $4}' | grep -Fx "$ip_servidor/24" >/dev/null; then
    echo "Este equipo no tiene $ip_servidor/24. Revisa el runner." >&2
    exit 1
fi
if [[ ! -s "$destino/secrets/esp32" ]]; then
    echo "Copia primero la clave MQTT de la placa en $destino/secrets/esp32." >&2
    exit 1
fi
docker info >/dev/null
docker compose version
command -v openssl >/dev/null
command -v curl >/dev/null
umask 077
mkdir -p "$destino"
# Los montajes de Compose deben sobrevivir a la limpieza del checkout.
cp -R api broker compose.yaml iniciar.sh tunel.sh panel.conf "$destino/"
cd "$destino"
chmod 755 broker
chmod 644 broker/acl broker/mosquitto.conf panel.conf
export MQTT_BIND="$ip_servidor"
export COMPOSE_PROJECT_NAME=telli-produccion
export COMPOSE_PROFILES=''
printf 'MQTT_BIND=%s\nCOMPOSE_PROJECT_NAME=%s\n' "$MQTT_BIND" "$COMPOSE_PROJECT_NAME" > .env
docker compose config -q
bash iniciar.sh
curl --fail --silent --show-error --max-time 10 http://127.0.0.1:8080/health
curl --fail --silent --show-error --max-time 10 http://127.0.0.1:8080/lecturas >/dev/null
docker compose ps
