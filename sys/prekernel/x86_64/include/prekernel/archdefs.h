#ifndef _PREKERNEL_ARCHDEFS_H
#define _PREKERNEL_ARCHDEFS_H

#include <sys/mem_units.h>
#include <sys/uapi/nyx/elf.h>

/* prekernel_startup_32 identity maps the low 4 GiB */
#define PREKERNEL_ARCH_ALLOC_LIMIT (4 * GiB)

#define PREKERNEL_ARCH_ELF_MACHINE  EM_AMD64
#define PREKERNEL_ARCH_R_RELATIVE   8 /* R_X86_64_RELATIVE */
#define PREKERNEL_ARCH_KERNEL_ALIGN (2 * MiB)

#endif
