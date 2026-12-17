#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
KDIR="${KDIR:-/lib/modules/$(uname -r)/build}"

echo "===== Kernel static analysis ====="

if command -v sparse >/dev/null 2>&1; then
    make -C "$KDIR" M="$ROOT/driver" clean
    make -C "$KDIR" M="$ROOT/driver" C=1 CF="-D__CHECK_ENDIAN__" modules
else
    echo "sparse not installed; running compiler warnings check"
    make -C "$KDIR" M="$ROOT/driver" clean
    make -C "$KDIR" M="$ROOT/driver" W=1 modules
fi

echo
echo "===== Userspace static analysis ====="

if command -v cppcheck >/dev/null 2>&1; then
    cppcheck --enable=warning,style,performance,portability \
        --suppress=missingIncludeSystem \
        --error-exitcode=1 \
        "$ROOT/userspace/driverctl" \
        "$ROOT/userspace/tests"
else
    echo "cppcheck not installed; skipping userspace static analysis"
fi

echo
echo "Static analysis completed."
