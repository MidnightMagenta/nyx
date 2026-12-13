# Prekernel x86_64 startup

The prekernel x86_64 startup code is located in `sys/prekernel/x86_64/head.S`

The prekernel on x86_64 provides two entry points which can be called by the protocol entry path:

## `prekernel_startup_32`

This entry path expects the processor to be in 32 bit protected mode, with paging disabled, interrupts disabled, flat 4 GiB code and data segments. The `esp` points at the stack top of an AT LEAST 16 KiB stack, `esi` contains the protocol argument passed to `prekernel_main()`. The entire image must be located below 4 GiB for this entry path.
The `prekernel_startup_32` will check that long mode is supported by the processor, identity map 4 GiB of memory from 0x0 using 2 MiB pages, set up a 64 bit GDT, and far jump into a 64 bit code segment, and zero extend the upper halves of `esp` and `edi` (x86_64 does not define the state of the upper halves of GPR's on mode switch).

### Detailed processor state at entry

- `esp` - points at the top of an at least 16 KiB page aligned stack
- `esi` - contains the pointer to the protocol argument
- interrupts must be disabled
- paging must be disabled
- the processor must be executing in R0
- the processor must be using flat 4 GiB code and data segments

## `prekernel_startup_64`

This entry path expects the processor to be in 64 bit long mode, with 4 level paging with AT LEAST the memory below PREKERNEL_ARCH_ALLOC_LIMIT identity mapped (that memory MUST include the image), `rsp` pointing at the top of an AT LEAST 16 KiB stack, `rdi` holds the protocol argument. `prekernel_startup_32` will also fall through to this path after it's far jump.
The `prekernel_startup_64` will load the prekernel GDT and reload the segment selectors, as well as clear the prekernel's bss, call `prekernel_relocate_self()`, and finally fall `prekernel_main()`. If `prekernel_main()` returns, it will call `prekernel_arch_halt()`.

### Detailed processor state at entry

- `rsp` - points at the top of an at least 16 KiB page aligned stack
- `rdi` - contains the pointer to the protocol argument
- interrupts must be disabled
- LA57 must be disabled
- memory below `PREKERNEL_ARCH_ALLOC_LIMIT` must be identity mapped.
- the processor must be executing in R0
- the GDT and segment state is undefined, but must at least support execution in 64 bit long mode.
