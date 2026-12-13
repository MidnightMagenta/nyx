#include <prekernel/arch.h>
#include <prekernel/prekernel.h>

#include <sys/types.h>
#include <sys/uapi/nyx/elf.h>

#define ELF64_R_TYPE(info) ((info) & 0xFFFFFFFF)

struct prekernel_rela {
    Elf64_Addr   r_offset;
    Elf64_Xword  r_info;
    Elf64_Sxword r_addend;
};

/* defined by the linker script */
extern const struct prekernel_rela __rela_dyn_start[];
extern const struct prekernel_rela __rela_dyn_end[];
extern const u64                   __prekernel_link_base;

/*
 * The prekernel is a static PIE, and may be loaded at any address. Apply the
 * dynamic relocations against the address it actually runs at.
 *
 * This runs before anything else in long mode, so it must not touch any data
 * that is itself subject to relocation. The relocations are applied even when
 * the image runs at its link address, as the linker is not required to fill
 * the relocated fields in.
 */
void prekernel_relocate_self() {
    u64 delta = (u64) __prekernel_start - __prekernel_link_base;

    for (const struct prekernel_rela *r = __rela_dyn_start; r < __rela_dyn_end; ++r) {
        if (ELF64_R_TYPE(r->r_info) != PREKERNEL_ARCH_R_RELATIVE) { prekernel_arch_halt(); }
        *(u64 *) (r->r_offset + delta) = (u64) r->r_addend + delta;
    }
}
