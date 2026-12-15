# Contributing

## Development

1. Fork or clone the repository.
2. Create a feature branch.
3. Make focused changes.
4. Build the userspace components.
5. Run the available tests.
6. Check formatting and static analysis where available.
7. Update documentation when behavior or interfaces change.
8. Submit a pull request describing the change and validation performed.

## Kernel Driver Changes

Kernel driver changes should preserve Linux kernel coding conventions,
correct synchronization, error handling, and userspace ABI compatibility.

## Commit Messages

Use concise commit messages describing the technical change, for example:

`driver: improve sensor sample buffering`
