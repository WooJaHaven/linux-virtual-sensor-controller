#!/usr/bin/env bash
set -uo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
cd "$ROOT"

failed=0
processed=0

run_test() {
    local test_path="$1"
    local rc

    echo
    echo "===== $test_path ====="

    if [[ ! -x "$test_path" ]]; then
        echo "FAIL: binary not found: $test_path"
        failed=1
        return
    fi

    timeout 15s "$test_path"
    rc=$?

    if [[ $rc -eq 0 ]]; then
        echo "PASS: $test_path"
        processed=$((processed + 1))
    elif [[ $rc -eq 77 ]]; then
        echo "SKIP: $test_path (device unavailable)"
        processed=$((processed + 1))
    else
        echo "FAIL: $test_path (exit $rc)"
        failed=1
    fi
}

TESTS=(
    build/tests/test_basic
    build/tests/test_ioctl
    build/tests/test_poll
    build/tests/test_errors
    build/tests/test_concurrency
)

for test_path in "${TESTS[@]}"; do
    run_test "$test_path"
done

SYSFS="/sys/class/virtual_industrial_sensor/visc0"
if [[ -d "$SYSFS" ]]; then
    echo
    echo "===== userspace/tests/test_sysfs.sh ====="
    if bash userspace/tests/test_sysfs.sh; then
        echo "PASS: sysfs test"
        processed=$((processed + 1))
    else
        echo "FAIL: sysfs test"
        failed=1
    fi
else
    echo
    echo "SKIP: sysfs test (device unavailable)"
fi

echo
echo "Tests processed: $processed"
exit "$failed"