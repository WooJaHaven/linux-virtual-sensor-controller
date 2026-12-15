# Integration Tests

Integration tests exercise the complete path:

userspace -> /dev/visc0 -> character driver -> platform driver -> virtual sensor.

The runtime suite is executed inside the compatible Linux 6.12 QEMU guest.
