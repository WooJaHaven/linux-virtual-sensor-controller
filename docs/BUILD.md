# Build

## Kernel module

```bash
KDIR="$HOME/embedded-kernel-project/linux"
make -C "$KDIR" M="$PWD/driver" modules
```

Kbuild's external-module interface is the supported mechanism for this
out-of-tree driver.

## Userspace

```bash
make -C userspace/driverctl
./scripts/build_userspace.sh
```

Runtime loading is reserved for a kernel-compatible Linux 6.12 environment.
