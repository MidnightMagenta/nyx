#ifndef _PREKERNEL_ARCH_H
#define _PREKERNEL_ARCH_H

#include <sys/compiler.h>
#include <sys/types.h>

#include <prekernel/archdefs.h>

void            prekernel_arch_console_init();
void            prekernel_arch_putc(char c);
void __noreturn prekernel_arch_halt();

void *prekernel_arch_pgtable_create();
void  prekernel_arch_map(void *pgtable, phys_addr_t paddr, virt_addr_t vaddr, u64 size);

void __noreturn prekernel_arch_enter_kernel(void *pgtable, virt_addr_t entry, phys_addr_t bootparams);

#endif
