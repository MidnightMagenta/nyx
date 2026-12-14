# Nyx documentation

This documentation covers building the [Nyx project](https://github.com/MidnightMagenta/nyx), the kernel's userspace interface, and the design of its individual components.

New pages must be added to one of the tables of contents below.

```{toctree}
:caption: Getting started
:maxdepth: 2

building
```

```{toctree}
:caption: Kernel
:maxdepth: 2

kernel/logging
kernel/syscall
```

```{toctree}
:caption: Kernel utilities library
:maxdepth: 2
libkern/basic_utils
```

```{toctree}
:caption: Prekernel
:maxdepth: 2

Overview <prekernel/prekernel>
Multiboot2 protocol <prekernel/protocol/multiboot2>
x86_64 startup <prekernel/x86_64/startup>
Relocations <prekernel/reloc>
Memory management <prekernel/memory>
x86_64 paging <prekernel/x86_64/paging>
Arch support functions <prekernel/arch_support_functions>
x86_64 support functions <prekernel/x86_64/arch_support_functions>
Linking <prekernel/link>
Library <prekernel/lib>
```

```{toctree}
:caption: Architecture
:maxdepth: 2

x86 system call ABI <arch/x86/syscall>
```

```{toctree}
:caption: Reference
:maxdepth: 2

Other symbols <generated/symbols>
```
