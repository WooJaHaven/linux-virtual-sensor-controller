# Testing

The test plan is layered:

1. Kbuild compile with Linux 6.12.
2. Sparse/static analysis.
3. Userspace ABI compilation.
4. QEMU guest module load/unload.
5. Character-device read/write/ioctl.
6. poll/select readiness.
7. sysfs configuration.
8. procfs/debugfs diagnostics.
9. concurrent readers/configuration.
10. Device Tree platform-driver binding.
11. cleanup/error-path validation.

Measurements are recorded only when actually observed.
