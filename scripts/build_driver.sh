#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
KDIR="${KDIR:-$HOME/embedded-kernel-project/linux}"

echo "KDIR=$KDIR"
make -C "$KDIR" M="$HOME/driver-build" clean
make -C "$KDIR" M="$HOME/driver-build" modules
modinfo "$HOME/driver-build/vsensor.ko"
