#!/usr/bin/env bash
set -euo pipefail
ROOTFS="${ROOTFS:-$PWD/rootfs}"
mkdir -p "$ROOTFS"/{bin,dev,etc,proc,sys,tmp}
echo "Created reproducible minimal rootfs staging directory: $ROOTFS"
