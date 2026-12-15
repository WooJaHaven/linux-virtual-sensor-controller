# Validation Evidence

This directory contains release-validation evidence for the Virtual Industrial Sensor Controller.

## Evidence Format

- `.txt` files contain raw/reproducible validation records.
- `.png` files are generated visual evidence snapshots derived directly from those validation records.
- Evidence is organized by build, driver, QEMU, userspace, and final release validation.

## Evidence Categories

- `build/` — build environment and compilation evidence
- `driver/` — driver source and ABI implementation evidence
- `qemu/` — QEMU validation evidence
- `userspace/` — userspace test-build evidence
- `final/` — final release-validation evidence

Only evidence produced from the actual project validation process is included.
Generated PNGs are presentation snapshots of the corresponding text evidence and are not substitutes for runtime validation.
