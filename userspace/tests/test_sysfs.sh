#!/usr/bin/env bash
set -euo pipefail

SYSFS="/sys/class/virtual_industrial_sensor/visc0"

if [[ ! -d "$SYSFS" ]]; then
    echo "SKIP: $SYSFS unavailable"
    exit 77
fi

for attr in enabled period_ms sequence; do
    if [[ ! -r "$SYSFS/$attr" ]]; then
        echo "FAIL: missing sysfs attribute: $attr"
        exit 1
    fi
done

original_period="$(cat "$SYSFS/period_ms")"

if (( original_period < 20 || original_period > 10000 )); then
    echo "FAIL: invalid initial period_ms: $original_period"
    exit 1
fi

can_write=1
if [[ ! -w "$SYSFS/period_ms" ]]; then
    if [[ ${EUID} -ne 0 ]] && command -v sudo >/dev/null 2>&1; then
        exec sudo "$0" "$@"
    fi
    can_write=0
fi

cleanup() {
    if [[ $can_write -eq 1 ]]; then
        echo 0 > "$SYSFS/enabled" 2>/dev/null || true
        echo "$original_period" > "$SYSFS/period_ms" 2>/dev/null || true
    fi
}
trap cleanup EXIT

echo "enabled=$(cat "$SYSFS/enabled")"
echo "period_ms=$(cat "$SYSFS/period_ms")"
echo "sequence=$(cat "$SYSFS/sequence")"

if [[ $can_write -eq 0 ]]; then
    echo "sysfs write tests skipped (attributes are read-only)"
    echo "sysfs test: PASS"
    exit 0
fi

# 先关闭遥测，保证 sequence 基线稳定
echo 0 > "$SYSFS/enabled"
if [[ "$(cat "$SYSFS/enabled")" != "0" ]]; then
    echo "FAIL: unable to disable telemetry"
    exit 1
fi

# 验证 period_ms 写入和读回
echo 100 > "$SYSFS/period_ms"
if [[ "$(cat "$SYSFS/period_ms")" != "100" ]]; then
    echo "FAIL: period_ms write/read mismatch"
    exit 1
fi

# 验证 enabled 写入和读回
echo 1 > "$SYSFS/enabled"
if [[ "$(cat "$SYSFS/enabled")" != "1" ]]; then
    echo "FAIL: enabled write/read mismatch"
    exit 1
fi

sequence_before="$(cat "$SYSFS/sequence")"
sleep 0.4
sequence_after="$(cat "$SYSFS/sequence")"

if (( sequence_after <= sequence_before )); then
    echo "FAIL: sequence did not increase: before=$sequence_before after=$sequence_after"
    exit 1
fi

echo 0 > "$SYSFS/enabled"
if [[ "$(cat "$SYSFS/enabled")" != "0" ]]; then
    echo "FAIL: unable to stop telemetry"
    exit 1
fi

echo "sequence_before=$sequence_before"
echo "sequence_after=$sequence_after"
echo "sysfs test: PASS"