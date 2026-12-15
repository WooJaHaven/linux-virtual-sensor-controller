#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
cd "$ROOT"

make -C userspace/driverctl
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 -I./driver/include \
    userspace/tests/test_basic.c -o build/test_basic
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 -I./driver/include \
    userspace/tests/test_ioctl.c -o build/test_ioctl
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 -I./driver/include \
    userspace/tests/test_poll.c -o build/test_poll
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 -I./driver/include \
    userspace/tests/test_errors.c -o build/test_errors
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 -pthread \
    userspace/tests/test_concurrency.c -o build/test_concurrency

for test in build/test_basic build/test_ioctl build/test_poll build/test_errors; do
    "$test" || [[ $? -eq 77 ]]
done

./build/test_concurrency
