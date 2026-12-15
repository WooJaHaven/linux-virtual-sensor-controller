#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
KDIR="${KDIR:-$HOME/embedded-kernel-project/linux}"

make -C "$KDIR" M="$HOME/driver-build" C=1 CF="-D__CHECK_ENDIAN__" modules
cppcheck --enable=warning,style,performance,portability \
         --suppress=missingIncludeSystem \
         "$ROOT/userspace/driverctl" "$ROOT/userspace/tests"
