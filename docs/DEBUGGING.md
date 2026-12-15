# Debugging

Runtime diagnostics are intentionally split:

- kernel log: `dmesg`
- sysfs: `/sys/class/virtual_sensor/visc0/`
- procfs: `/proc/virtual_sensor`
- debugfs: `/sys/kernel/debug/virtual_sensor/status`

These interfaces are diagnostic/configuration surfaces, not replacements for
the stable ioctl ABI.
