#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
KDIR="${KDIR:-/lib/modules/$(uname -r)/build}"

if [[ ! -d "$KDIR" ]]; then
    echo "ERROR: kernel build directory not found: $KDIR" >&2
    echo "Set KDIR=/path/to/linux-6.12 or install matching kernel headers." >&2
    exit 1
fi

echo "KDIR=$KDIR"

make -C "$KDIR" M="$ROOT/driver" clean
make -C "$KDIR" M="$ROOT/driver" modules

modinfo "$ROOT/driver/vsensor.ko"