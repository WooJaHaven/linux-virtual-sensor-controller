#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

echo "===== KERNEL STYLE CHECK ====="

if command -v clang-format >/dev/null 2>&1; then
    echo "clang-format: available"
    find "$ROOT/driver" -type f \( -name '*.c' -o -name '*.h' \) \
        -print0 | xargs -0 -r clang-format --dry-run --Werror \
        --style=file
else
    echo "clang-format: not installed; skipping formatter validation"
fi

echo
echo "Kernel style check completed."
