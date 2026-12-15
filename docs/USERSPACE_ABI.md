# Userspace ABI

The stable userspace contract is defined in:

`driver/include/virtual_sensor_uapi.h`

It contains fixed-width structures and ioctl request definitions. The driver
validates configuration ranges and uses `copy_to_user()` / `copy_from_user()`
for user/kernel memory boundaries.
