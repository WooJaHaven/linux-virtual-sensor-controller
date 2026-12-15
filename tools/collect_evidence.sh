#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT="$ROOT/screenshots"

mkdir -p "$OUT"

echo "===== COLLECT PROJECT EVIDENCE ====="

{
    echo "Linux Device Driver Development"
    echo "Virtual Industrial Sensor Controller"
    echo
    echo "Date: $(date -Is)"
    echo
    echo "===== PROJECT ====="
    printf 'Root: %s\n' "$ROOT"
    echo
    echo "===== USERSpace BUILD ====="
    file "$ROOT/userspace/driverctl/driverctl" 2>/dev/null || true
    echo
    echo "===== DRIVER ARTIFACT ====="
    modinfo "$ROOT/build/driver/vsensor.ko" 2>/dev/null || true
    echo
    echo "===== KERNEL ====="
    make -s -C "$HOME/embedded-kernel-project/linux" kernelversion 2>/dev/null || true
    echo
    echo "===== ROOTFS ====="
    ls -lh "$ROOT/build/rootfs.cpio.gz" 2>/dev/null || true
    gzip -t "$ROOT/build/rootfs.cpio.gz" 2>/dev/null \
        && echo "ROOTFS: OK" || true
    echo
    echo "===== KERNEL IMAGE ====="
    ls -lh "$ROOT/build/kernel/bzImage" 2>/dev/null || true
    echo
    echo "===== DEVICE TREE ====="
    ls -lh "$ROOT/build/dtb/virtual-sensor.dtb" 2>/dev/null || true
} | tee "$OUT/final-validation.txt"

echo
echo "Evidence written to:"
echo "$OUT/final-validation.txt"
