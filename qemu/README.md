# QEMU Runtime

Runtime validation is performed in a Linux 6.12 guest because the host WSL
kernel is currently 6.18.x while the project deliberately builds against a
reproducible Linux 6.12 source tree.

The guest will eventually provide:
- compatible kernel/module ABI
- Device Tree platform device
- `/dev/visc0`
- sysfs/debugfs/procfs
- userspace integration tests

No host-module load is claimed until the guest kernel ABI matches.
