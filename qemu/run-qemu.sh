#!/usr/bin/env bash
set -euo pipefail

PROJECT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

exec qemu-system-x86_64 \
    -kernel "$PROJECT/build/kernel/bzImage" \
    -initrd "$PROJECT/build/rootfs.cpio.gz" \
    -append "console=ttyS0 rdinit=/init" \
    -nographic \
    -m 512M \
    -smp 1
