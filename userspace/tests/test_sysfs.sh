#!/usr/bin/env bash
set -euo pipefail

SYSFS="/sys/class/virtual_industrial_sensor/visc0"

if [[ ! -d "$SYSFS" ]]; then
    echo "SKIP: $SYSFS unavailable"
    exit 77
fi

echo "enabled=$(cat "$SYSFS/enabled")"
echo "period_ms=$(cat "$SYSFS/period_ms")"
echo "sequence=$(cat "$SYSFS/sequence")"
echo "sysfs test: PASS"
