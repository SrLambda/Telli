#!/usr/bin/env bash
set -euo pipefail
if [[ ${1:-} == production ]]; then
  token="${CLOUDFLARE_TUNNEL_TOKEN:?Falta el secreto CLOUDFLARE_TUNNEL_TOKEN en production}"
fi
unset CLOUDFLARE_TUNNEL_TOKEN
cd "$(dirname "$0")"
umask 077
mkdir -p .tunel
if [[ ${1:-} == production || ! -s .tunel/token || ${1:-} == renovar ]]; then
  if [[ ${1:-} != production ]]; then
    read -rsp 'Token del túnel telly (solo el token): ' token
    echo
  fi
  [[ $token =~ ^[a-zA-Z0-9_+/=-]{40,}$ ]] || { echo 'Revisa el token.'; exit 1; }
  tmp=$(mktemp .tunel/token.XXXXXXXX)
  trap 'rm -f "$tmp"' EXIT
  printf '%s' "$token" > "$tmp"
  unset token
  mv "$tmp" .tunel/token
fi
export TUNNEL_UID="$(stat -c %u .tunel/token)"
docker compose --profile remoto up -d panel
docker compose --profile remoto up -d --no-deps --force-recreate cloudflared
docker compose --profile remoto logs --tail 10 cloudflared
