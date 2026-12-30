#!/usr/bin/env bash
# Copia inicial después de detener el servicio local.
set -euo pipefail
cd "$(dirname "$0")"
umask 077
destino=telli@192.168.88.245
test -s secrets/esp32 && test -s datos/telly.sqlite || { echo "Falta la clave o la base local." >&2; exit 1; }
activos=$(docker compose --profile remoto ps -q)
[[ -z "$activos" ]] || { echo "Detén primero los contenedores locales." >&2; exit 1; }
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
mkdir "$tmp/secrets" "$tmp/datos"
cat secrets/esp32 > "$tmp/secrets/esp32"
python3 - "$tmp/datos/telly.sqlite" <<'PY'
import sys, sqlite3
with sqlite3.connect("file:datos/telly.sqlite?mode=ro", uri=True) as src, sqlite3.connect(sys.argv[1]) as dst:
    src.backup(dst)
    if dst.execute("pragma integrity_check").fetchall() != [("ok",)]:
        raise SystemExit("Copia SQLite dañada")
    print("Lecturas copiadas:", dst.execute("select count(*) from lecturas").fetchone()[0])
PY
tar -C "$tmp" -cf - secrets/esp32 datos/telly.sqlite | ssh -T "$destino" '
set -eu
umask 077
mkdir -p "$HOME/telli-produccion"
cd "$HOME/telli-produccion"
mkdir -p secrets datos
for file in secrets/esp32 datos/telly.sqlite; do
    if [ -e "$file" ]; then echo "Ya existe $file. Se cancela la copia." >&2; exit 1; fi
done
stage=$(mktemp -d .copia.XXXXXXXX)
trap "rm -rf $stage" EXIT
tar -C "$stage" -xf -
chmod 600 "$stage/secrets/esp32" "$stage/datos/telly.sqlite"
ln "$stage/datos/telly.sqlite" datos/telly.sqlite
ln "$stage/secrets/esp32" secrets/esp32
echo "Copia inicial instalada en $HOME/telli-produccion"
'
