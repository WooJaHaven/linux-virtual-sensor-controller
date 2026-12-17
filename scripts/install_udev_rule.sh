#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
RULE_SRC="$ROOT/udev/99-visc.rules"
RULE_DST="/etc/udev/rules.d/99-visc.rules"

if [[ ${EUID} -ne 0 ]]; then
    exec sudo "$0" "$@"
fi

install -m 0644 "$RULE_SRC" "$RULE_DST"
udevadm control --reload-rules
udevadm trigger --action=change \
    /sys/class/virtual_industrial_sensor/visc0 2>/dev/null || true

echo "Installed: $RULE_DST"