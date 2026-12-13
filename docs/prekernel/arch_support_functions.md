# Prekernel arch support functions

## `prekernel_arch_enter_kernel()`

Effective signature:

`void __noreturn prekernel_arch_enter_kernel(u64 page_tables, u64 entry, u64 boot_params)`

This function is responsible for handing control off to the kernel. It switches to the new page tables created by the prekernel which map the kernel, the identity map, and the direct map, and jumps to the kernel entry point, with the `boot_params` argument passed as the first argument to the kernel.

## `prekernel_arch_halt()`

Effective signature:

`void __noreturn prekernel_arch_halt()`

This function stops the CPU. It is used early on in prekernel code to "panic", when `prekernel_panic()` is not yet available.

## `prekernel_arch_pgtable_create()`

Signature:

`void *prekernel_arch_pgtable_create()`

This function is responsible for allocating a new page table.

## `prekernel_arch_map()`

Signature:

`void prekernel_arch_map(void *pgtable, phys_addr_t paddr, virt_addr_t vaddr, u64 size);`

This function maps `size` bytes at the address `paddr` to the virtual address `vaddr` in the `pgtable` page tables. Mapping the same `vaddr` to a different `paddr` causes a prekernel panic.

## `prekernel_arch_console_init()`

Signature:

`void prekernel_arch_console_init();`

This function initializes the early output device for prekernel logging. This log is not preserved for the kernel. It may not be 'reprinted' afterward. After a call to this function, prekernel logging utilities may be used.

## `prekernel_arch_putc()`

Signature:

`void prekernel_arch_putc(char c)`

This function outputs one character (byte) to the early output device.
