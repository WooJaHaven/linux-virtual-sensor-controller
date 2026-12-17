#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
DEFAULT_CROSS_COMPILE="/home/book/100ask_imx6ull-sdk/ToolChain/gcc-linaro-6.2.1-2016.11-x86_64_arm-linux-gnueabihf/bin/arm-linux-gnueabihf-"
CROSS_COMPILE="${CROSS_COMPILE:-$DEFAULT_CROSS_COMPILE}"
KDIR="${KDIR:-/home/book/100ask_imx6ull-sdk/Linux-4.9.88}"

CC="${CROSS_COMPILE}gcc"
OUT="$ROOT/build/arm"
COMMON_FLAGS=(
    -std=c11
    -Wall
    -Wextra
    -Wpedantic
    -O2
    -static
    "-I$ROOT/driver/include"
)

if [[ ! -x "$CC" ]]; then
    echo "ERROR: ARM cross compiler not found: $CC" >&2
    exit 1
fi

if [[ ! -d "$KDIR" ]]; then
    echo "ERROR: kernel source directory not found: $KDIR" >&2
    exit 1
fi

mkdir -p "$OUT"

echo "CROSS_COMPILE=$CROSS_COMPILE"
echo "KDIR=$KDIR"

make -C "$KDIR" ARCH=arm CROSS_COMPILE="$CROSS_COMPILE" \
    M="$ROOT/driver" modules

"$CC" "${COMMON_FLAGS[@]}" \
    "$ROOT/userspace/driverctl/main.c" \
    "$ROOT/userspace/driverctl/commands.c" \
    -o "$OUT/driverctl"

for test in test_basic test_ioctl test_poll test_errors; do
    "$CC" "${COMMON_FLAGS[@]}" \
        "$ROOT/userspace/tests/${test}.c" \
        -o "$OUT/${test}"
done

"$CC" "${COMMON_FLAGS[@]}" -pthread \
    "$ROOT/userspace/tests/test_concurrency.c" \
    -o "$OUT/test_concurrency"

echo "ARM build completed: $OUT"
