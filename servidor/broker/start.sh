#!/bin/sh
set -eu
chmod 755 /auth
umask 077
for user in api esp32; do
    printf '%s:%s\n' "$user" "$(cat /keys/$user)"
done > /auth/passwd
mosquitto_passwd -U /auth/passwd
chown mosquitto:mosquitto /auth/passwd
exec mosquitto -c /config/mosquitto.conf
