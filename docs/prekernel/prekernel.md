# Prekernel

The Nyx prekernel is responsible for loading the embedded kernel image to its runtime address, while applying KASLR relocations if needed, and decompressing kernels if compressed images are used, and translating the protocol boot information into the kernel's generic bootparams struct.

> [!note]
> KASLR and compressed kernels are not yet implemented.

## Rationale

Implementing protocol-specific handling inside a small prekernel allows the kernel itself to be bootloader-agnostic, making the surface area dependent on an external dependency as small as possible.

Additionally, this allows supporting multiple bootloaders and boot protocols with minimal additional code.

Furthermore, the prekernel being responsible for loading and relocating the kernel significantly simplifies the kernel's boot, removing the need for self-relocation or self-decompression, and removing the need for one binary to be running in several different contexts (e.g. start in low memory, relocate to high memory). As well as allowing implementing new features, such as KASLR or a new compression algorithm, much simpler.

## Basic prekernel boot flow

The protocol layer defines the entry point into the prekernel, which is responsible for providing at least 16 KiB of stack space, as well as creating its own context, which will later be passed to protocol helper functions to obtain information about the boot.

The protocol then jumps to its architecture entry point (see `docs/prekernel/[arch]/startup.md` for information on entry points), which then appropriately sets up the processor (for example, on x86_64 this might involve switching to long mode), and calls `prekernel_main()`.

The prekernel then initializes its own memory allocator, loads the kernel, sets up the bootparams structure, and paging structures, and jumps to the kernel's entry point.

The bootparams pointer is passed as the first argument to the kernel's entry point.

### Prekernel allocator initialization

The prekernel uses a range allocator, initialized from the bootloader-provided memory map, as well as protocol-reserved ranges (e.g. the boot information itself on Multiboot2).

The prekernel allocator initialization function will call protocol helpers to obtain the memory ranges it's allowed to use.

Memory above PREKERNEL_ARCH_ALLOC_LIMIT will not be available to the allocator.

For detailed information on the prekernel memory allocator, see [the allocator documentation](memory.md).

### Kernel loading

The kernel is embedded inside the prekernel's binary as an ELF blob. The prekernel locates the blob by utilizing the link symbols `__kernel_blob_start` and `__kernel_blob_end`.

During loading, the ELF's ehdr will be checked, that the magic is equal to `ELFMAG`, that the class is `ELFCLASS64`, data is `ELFDATA2LSB`, the version is `EV_CURRENT`, and machine is `PREKERNEL_ARCH_ELF_MACHINE`, and that the type is supported (ET_EXEC or ET_DYN).

> [!note]
> Only ET_EXEC is supported right now.

Additionally, it will be checked that the phdrs fit within the kernel blob.

If any of the above checks fail, the boot is stopped, and the prekernel panics.

The kernel load range is then calculated from the phdrs, and a kernel load area is allocated wholesale as a BOOT_RESERVED memory type, and zeroed.

Finally, the kernel segments are copied out to the allocated area, preserving segment offsets in physical memory.

### bootparams structure setup

Next, the bootparams structure is created, by calling protocol helper functions to obtain the required information. For the definition of the bootparams structure, see `sys/arch/[arch]/include/bootparams.h`.

The bootparams is composed primarily of 8-byte values. The current version of the bootparams structure is `BP_VERSION_2`. `BP_VERSION_1` is deprecated, and may be rejected by the kernel in the future.

The bootparams allocation contains all additional arrays after the core bootparams structure, to minimize the number of allocations needed in the prekernel context.

The memory layout of the bootparams structure is `[struct boot_params][cmdline\0][pad][rsdp]`.

### Page table setup

The prekernel identity maps all physical memory except for types `RESERVED` and `BAD`, as well as maps it to `ARCH_DIRECT_MAP_BASE`.

Additionally, the kernel is mapped to its final runtime address, and the prekernel is mapped to its own runtime address. These page tables must be replaced by the kernel by the time the kernel's own boot is complete.

### Final memory map setup

The memory map is set up last, as after it's finalized the prekernel may not allocate memory anymore. It may contain overlapping regions and holes. The kernel is responsible for sanitizing the memory map according to memory type precedence.
