#ifndef _X86_ASI_ELF_H
#define _X86_ASI_ELF_H

#include <sys/uapi/nyx/elf.h>

#define ELFCLASS   ELFCLASS64
#define ELFDATA    ELFDATA2LSB
#define ELFMACHINE EM_AMD64

#define ELF_ET_DYN_BASE 0x0000555555554000ull

#define ELF_PLATFORM "x86_64"
#define ELF_HWCAP    arch_elf_hwcap()

unsigned long arch_elf_hwcap();

#endif
