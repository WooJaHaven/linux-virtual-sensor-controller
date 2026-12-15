#!/usr/bin/env bash
set -euo pipefail
echo "QEMU kernel build helper"
echo "Use the Linux 6.12 source configured by the project environment."
echo "KDIR=${KDIR:-$HOME/embedded-kernel-project/linux}"
