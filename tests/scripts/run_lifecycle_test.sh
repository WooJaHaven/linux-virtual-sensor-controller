#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
MODULE="$ROOT/driver/vsensor.ko"
DRIVERCTL="$ROOT/userspace/driverctl/driverctl"

SYSFS="/sys/class/virtual_industrial_sensor/visc0"
DRIVER_DIR="/sys/bus/platform/drivers/virtual_industrial_sensor"
DEVICE_NAME="virtual_industrial_sensor"

if [[ ${EUID} -ne 0 ]]; then
    exec sudo "$0" "$@"
fi

if [[ ! -f "$MODULE" || ! -x "$DRIVERCTL" ]]; then
    echo "ERROR: build driver and userspace first" >&2
    exit 1
fi

cleanup() {
    rmmod vsensor 2>/dev/null || true
}
trap cleanup EXIT

rmmod vsensor 2>/dev/null || true
insmod "$MODULE"

for _ in $(seq 1 50); do
    [[ -e /dev/visc0 && -d "$SYSFS" ]] && break
    sleep 0.1
done

if [[ ! -e /dev/visc0 || ! -d "$SYSFS" ]]; then
    echo "FAIL: device did not appear" >&2
    exit 1
fi

dmesg -C || true

"$DRIVERCTL" reset
"$DRIVERCTL" stream 1 >/tmp/visc_reader.log 2>&1 &
reader_pid=$!
sleep 0.2

mount -t debugfs none /sys/kernel/debug 2>/dev/null || true

exec 3</proc/virtual_sensor
exec 4</sys/kernel/debug/virtual_sensor/status

echo "$DEVICE_NAME" > "$DRIVER_DIR/unbind"

if wait "$reader_pid"; then
    echo "FAIL: blocking reader should fail after unbind" >&2
    exit 1
fi

cat <&3 >/tmp/visc_proc.log 2>&1 || true
cat <&4 >/tmp/visc_debug.log 2>&1 || true
exec 3<&-
exec 4<&-

if dmesg | grep -Eiq \
    'BUG:|Oops|use-after-free|refcount_warn_saturate|general protection'; then
    echo "FAIL: kernel warning found in dmesg" >&2
    dmesg | tail -50 >&2
    exit 1
fi

echo "$DEVICE_NAME" > "$DRIVER_DIR/bind"

for _ in $(seq 1 50); do
    [[ -e /dev/visc0 ]] && break
    sleep 0.1
done

if [[ ! -e /dev/visc0 ]]; then
    echo "FAIL: /dev/visc0 did not appear after rebind" >&2
    exit 1
fi

"$DRIVERCTL" status
echo "lifecycle test: PASS"