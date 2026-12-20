# Nyx Operating System

Nyx is a monolithic kernel written (mostly) in C, currently supporting x86_64, aiming for POSIX compliance.

> [!CAUTION]
> This code runs in supervisor mode. It has not been extensively tested on real hardware. It may cause irreversible damage to the computer or corrupt data. Run it on real hardware at your own risk.

## Features

- Executing ELF binaries in userspace
- Virtual filesystem, with a ramfs filesystem implementation
- Physical and virtual memory management
- Preemptive scheduling
- A basic set of system calls (see [syscall documentation](docs/kernel/syscall.md))

## Getting started

You may run the commands below to run the kernel in QEMU.
You will need a gcc 16.0.0 or later cross compiler for the x86_64-elf target triplet to complete the instructions below. For instructions on obtaining such a compiler, please see the [OSDev Wiki Article](https://wiki.osdev.org/GCC_Cross-Compiler).
Additionally, you will need a host compiler (ideally gcc), Make and Ninja installed, as well as Python 3 for `kconfiglib`, and bash for several pre/post build scripts.
To run the kernel in QEMU, you must also have qemu-system installed.

```sh
git clone https://github.com/MidnightMagenta/nyx.git && cd nyx
make ARCH="x86_64" CROSS_COMPILE="x86_64-elf-" CONFIGURATION="basic_x86_64.default" defconfig
make ARCH="x86_64" CROSS_COMPILE="x86_64-elf-"
./dbg run
```

For detailed information, see [build instructions](docs/building.md).

## Documentation

The documentation is available at nyx-os.org.

Alternatively the latest documentation may be obtained by running `make docs`.

The following dependencies must be installed:

- GNU Make
- Doxygen
- Python 3
- Sphinx
- Breathe
- sphinx-rtd-theme
- MyST-Parser

The docs will be generated into `build/docs`.

## Roadmap

The far-future goal for this kernel is implementing enough userspace that one could reasonably develop Nyx on an OS built on top of Nyx.
This goal requires the implementation of several features, such as persistent storage, networking, some sort of graphical output (not necessarily full GPU support though), and so on.

The near-future roadmap is detailed below (updated 2026-12-13):

(`-` = not started, `~` = doing, `✓` = done)

| feature                                    | status | completion date |
| ------------------------------------------ | ------ | --------------- |
| Document existing kernel code              | ~      |                 |
| SMP                                        | -      |                 |
| persistent storage / block devices         | -      |                 |
| persistent storage filesystems (e.g. ext2) | -      |                 |
| KASLR and compressed kernels               | -      |                 |

## License

This project is licensed under the GPL Version 2 (only) license. See [LICENSE](LICENSE).
