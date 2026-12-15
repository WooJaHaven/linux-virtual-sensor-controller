# Release Checklist

## Source Integrity

- [ ] Development backups removed
- [ ] Unintended empty files removed
- [ ] Placeholder and unfinished-code scan completed
- [ ] Secret scan completed
- [ ] Git whitespace check passes
- [ ] Every implemented source file reviewed

## Build

- [ ] Kernel module builds successfully
- [ ] vsensor.ko generated
- [ ] Module metadata verified
- [ ] Userspace utility builds successfully
- [ ] All userspace test binaries build

## Runtime

- [ ] QEMU boots
- [ ] Driver probes
- [ ] Character device created
- [ ] Sysfs validated
- [ ] Character-device read validated
- [ ] IOCTL validated
- [ ] Poll validated
- [ ] Concurrency validated
- [ ] Telemetry validated
- [ ] Start/stop behavior validated

## Documentation

- [ ] Professional README
- [ ] Architecture documentation
- [ ] Build documentation
- [ ] Testing documentation
- [ ] Userspace ABI documentation
- [ ] Device Tree documentation
- [ ] Doxygen configuration
- [ ] Evidence documentation

## GitHub Repository

- [ ] GitHub Actions workflow
- [ ] Bug-report template
- [ ] Feature-request template
- [ ] Pull-request template
- [ ] Generated artifacts ignored
- [ ] Screenshots/evidence organized
- [ ] Final Git review completed
- [ ] Final commit created
- [ ] GitHub push completed
- [ ] Rendered README verified
