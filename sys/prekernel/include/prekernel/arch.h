#ifndef _PREKERNEL_ARCH_H
#define _PREKERNEL_ARCH_H

#include <sys/compiler.h>
#include <sys/types.h>

#include <prekernel/archdefs.h>

/**
 * @brief Initializes the early output device for prekernel logging.
 *
 * This log is not preserved for the kernel. It may not be 'reprinted' afterward. After a call to this function,
 * prekernel logging utilities may be used.
 */
void prekernel_arch_console_init();

/**
 * @brief Outputs one character (byte) to the early output device.
 *
 * @param c The character to output.
 */
void prekernel_arch_putc(char c);

/**
 * @brief Stops the CPU.
 *
 * Used early on in prekernel code to "panic", when `prekernel_panic()` is not yet available.
 */
void __noreturn prekernel_arch_halt();

/**
 * @brief Allocates a new page table.
 *
 * @return A pointer to the new page table.
 */
void *prekernel_arch_pgtable_create();

/**
 * @brief Maps `size` bytes at the address `paddr` to the virtual address `vaddr` in the `pgtable` page tables.
 *
 * Mapping the same `vaddr` to a different `paddr` causes a prekernel panic.
 *
 * @param pgtable The page tables to create the mapping in.
 * @param paddr   The physical address to map.
 * @param vaddr   The virtual address to map `paddr` to.
 * @param size    The number of bytes to map.
 */
void prekernel_arch_map(void *pgtable, phys_addr_t paddr, virt_addr_t vaddr, u64 size);

/**
 * @brief Hands control off to the kernel.
 *
 * Switches to the new page tables created by the prekernel which map the kernel, the identity map, and the direct
 * map, and jumps to the kernel entry point, with the `bootparams` argument passed as the first argument to the kernel.
 *
 * @param pgtable    The page tables to switch to.
 * @param entry      The kernel entry point.
 * @param bootparams The bootparams pointer passed as the first argument to the kernel.
 */
void __noreturn prekernel_arch_enter_kernel(void *pgtable, virt_addr_t entry, phys_addr_t bootparams);

#endif
