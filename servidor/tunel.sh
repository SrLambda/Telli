#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
umask 077
mkdir -p .tunel
if [[ ! -s .tunel/token || ${1:-} == renovar ]]; then
  read -rsp 'Token del túnel telly (solo el token): ' token
  echo
  [[ $token =~ ^[a-zA-Z0-9_+/=-]{40,}$ ]] || { echo 'Revisa el token.'; exit 1; }
  printf '%s' "$token" > .tunel/token
  unset token
fi
export TUNNEL_UID="$(stat -c %u .tunel/token)"
docker compose --profile remoto up -d panel
docker compose --profile remoto up -d --no-deps --force-recreate cloudflared
docker compose --profile remoto logs --tail 10 cloudflared
