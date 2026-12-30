#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
docker info >/dev/null
umask 077
mkdir -p secrets datos
for user in api esp32; do
    if [[ ! -s secrets/$user ]]; then
        openssl rand -hex 24 > "secrets/$user"
    fi
done
docker compose up -d --build --wait --wait-timeout 90
echo "Panel en http://127.0.0.1:8080"
