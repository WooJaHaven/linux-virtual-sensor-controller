# Phase 1 — Core Driver

## Frozen scope

Phase 1 establishes:

- Linux 6.12 external-module build
- character-device interface
- read/write/ioctl/poll
- synchronized buffering
- synthetic telemetry workqueue
- sysfs
- procfs
- debugfs
- userspace controller
- ABI/error-path/poll/concurrency test harness

Platform/Device Tree runtime and QEMU guest validation are subsequent phases.
