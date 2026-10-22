# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2026 Ruslan Pavluchenko
#
# Запуск брокера для эмулятора Centauri Carbon 2.
#   bash elegoo_cc2_broker.sh [код_доступа]
# Код доступа по умолчанию: 123456 (пароль SDK, если код на принтере не задан).
set -eu
CODE="${1:-123456}"
HERE="$(cd "$(dirname "$0")" && pwd)"
WORK="${TMPDIR:-/tmp}/idryer-cc2-broker"
MOSQ="${MOSQUITTO:-/opt/homebrew/sbin/mosquitto}"
PASSWD="${MOSQUITTO_PASSWD:-/opt/homebrew/bin/mosquitto_passwd}"
mkdir -p "$WORK"
rm -f "$WORK/passwd"
touch "$WORK/passwd"
chmod 600 "$WORK/passwd"
"$PASSWD" -b "$WORK/passwd" elegoo "$CODE"
sed "s|@PASSWORD_FILE@|$WORK/passwd|" "$HERE/elegoo_cc2_mosquitto.conf" > "$WORK/mosquitto.conf"
echo "Брокер CC2: порт 1885, логин elegoo, пароль $CODE"
exec "$MOSQ" -c "$WORK/mosquitto.conf"
