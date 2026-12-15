# Linux Driver Model

The module registers a `platform_driver` with a Device Tree match table.
`probe()` owns device initialization and character-device registration;
`remove()` stops asynchronous work and tears down exported interfaces.

The character device is an application-facing ABI, while the platform-driver
layer represents the kernel's hardware-discovery boundary.
