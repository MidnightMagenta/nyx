# Prekernel x86_64 support functions

## `prekernel_arch_enter_kernel()`

Implemented in `sys/prekernel/x86_64/head.S`. Loads `cr3` with `page_tables`, puts the bootparams pointer in rdi, and jumps to the address passed in rsi.

## `prekernel_arch_halt()`

Implemented in `sys/prekernel/x86_64/head.S`. Implemented as a simple `hlt` loop.

## `prekernel_arch_pgtable_create()`

Implemented in `sys/prekernel/x86_64/paging.h`. Allocates one page table.

## `prekernel_arch_map()`

Implemented in `sys/prekernel/x86_64/paging.h`. Maps paddr to vaddr, may use 4 KiB or 2 MiB pages.

## `prekernel_arch_console_init()`

Implemented in `sys/prekernel/x86_64/serial.c`, initializes the UART device.

## `prekernel_arch_putc()`

Implemented in `sys/prekernel/x86_64/serial.c`, outputs the bytes synchronously to a UART.
