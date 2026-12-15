# Unit Test Strategy

The kernel-facing unit layer is intentionally kept small because most driver
logic depends on kernel primitives. Pure userspace ABI and state-transition
tests live under `userspace/tests/`. Kernel runtime behavior is validated in
the reproducible QEMU environment.
