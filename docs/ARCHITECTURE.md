# Architecture

```text
Userspace driverctl/tests
        |
        v
     /dev/visc0
        |
        v
 Character-device file operations
        |
        +--> ioctl ABI
        +--> read/write
        +--> poll/wait queue
        |
        v
 Virtual sensor driver core
        |
        +--> synchronized ring buffer
        +--> telemetry workqueue
        +--> sysfs
        +--> procfs
        +--> debugfs
        |
        v
 Platform Driver
        |
        v
 Device Tree / firmware description
        |
        v
 Reproducible virtual sensor model
```

The telemetry stream is synthetic by design. It is not presented as a physical
measurement.
