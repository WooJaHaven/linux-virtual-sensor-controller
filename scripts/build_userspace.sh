#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT="$ROOT/build/tests"
CC="${CC:-gcc}"
COMMON_FLAGS=(-std=c11 -Wall -Wextra -Wpedantic -O2 "-I$ROOT/driver/include")

mkdir -p "$OUT"

make -C "$ROOT/userspace/driverctl" clean all

"$CC" "${COMMON_FLAGS[@]}" \
    "$ROOT/userspace/tests/test_basic.c" \
    -o "$OUT/test_basic"

"$CC" "${COMMON_FLAGS[@]}" \
    "$ROOT/userspace/tests/test_ioctl.c" \
    -o "$OUT/test_ioctl"

"$CC" "${COMMON_FLAGS[@]}" \
    "$ROOT/userspace/tests/test_poll.c" \
    -o "$OUT/test_poll"

"$CC" "${COMMON_FLAGS[@]}" \
    "$ROOT/userspace/tests/test_errors.c" \
    -o "$OUT/test_errors"

"$CC" "${COMMON_FLAGS[@]}" -pthread \
    "$ROOT/userspace/tests/test_concurrency.c" \
    -o "$OUT/test_concurrency"

echo "Built userspace tools and tests in $OUT"