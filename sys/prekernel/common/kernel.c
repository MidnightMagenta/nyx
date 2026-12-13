#include <prekernel/arch.h>
#include <prekernel/prekernel.h>

#include <sys/limits.h>
#include <sys/minmax.h>
#include <sys/stddef.h>
#include <sys/types.h>
#include <sys/uapi/nyx/elf.h>

#include <asi/page.h>
#include <asi/setupdata.h>

static const Elf64_Ehdr *prekernel_kernel_ehdr(u64 blob_size) {
    const Elf64_Ehdr *ehdr = (const Elf64_Ehdr *) __kernel_blob_start;

    if (blob_size < sizeof(*ehdr) || prekernel_memcmp(ehdr->e_ident, ELFMAG, SELFMAG) != 0) {
        prekernel_panic("kernel image is not an ELF file");
    }

    if (ehdr->e_ident[EI_CLASS] != ELFCLASS64 || ehdr->e_ident[EI_DATA] != ELFDATA2LSB ||
        ehdr->e_version != EV_CURRENT || ehdr->e_machine != PREKERNEL_ARCH_ELF_MACHINE) {
        prekernel_panic("kernel image is not built for this machine");
    }

    // TODO: minor, KASLR - accept ET_DYN kernel images
    if (ehdr->e_type != ET_EXEC) { prekernel_panic("unsupported kernel image type %u", ehdr->e_type); }

    if (ehdr->e_phentsize != sizeof(Elf64_Phdr) || ehdr->e_phoff > blob_size ||
        ehdr->e_phnum > (blob_size - ehdr->e_phoff) / sizeof(Elf64_Phdr)) {
        prekernel_panic("kernel image program headers out of bounds");
    }

    return ehdr;
}

void prekernel_load_kernel(struct prekernel_kernel *kernel) {
    u64               blob_size = (u64) (__kernel_blob_end - __kernel_blob_start);
    const Elf64_Ehdr *ehdr      = prekernel_kernel_ehdr(blob_size);
    const Elf64_Phdr *phdrs     = (const Elf64_Phdr *) (__kernel_blob_start + ehdr->e_phoff);
    virt_addr_t       lo        = U64_MAX;
    virt_addr_t       hi        = 0;
    phys_addr_t       phys;

    for (u16 i = 0; i < ehdr->e_phnum; ++i) {
        const Elf64_Phdr *ph = &phdrs[i];

        if (ph->p_type != PT_LOAD || ph->p_memsz == 0) { continue; }

        if (ph->p_filesz > ph->p_memsz || ph->p_offset > blob_size || ph->p_filesz > blob_size - ph->p_offset) {
            prekernel_panic("kernel image segment %u out of bounds", i);
        }

        lo = MIN(lo, ph->p_vaddr);
        hi = MAX(hi, ph->p_vaddr + ph->p_memsz);
    }

    if (lo >= hi) { prekernel_panic("kernel image has no loadable segments"); }

    lo = PG_ALIGN_DN(lo);
    hi = PG_ALIGN_UP(hi);

    if (ehdr->e_entry < lo || ehdr->e_entry >= hi) { prekernel_panic("kernel entry point outside of the image"); }

    kernel->link_base = lo;
    kernel->virt_base = lo;
    kernel->size      = hi - lo;
    kernel->entry     = ehdr->e_entry - kernel->link_base + kernel->virt_base;

    phys = prekernel_alloc(kernel->size, PREKERNEL_ARCH_KERNEL_ALIGN, MMAP_TYPE_BOOT_RESERVED);
    if (!phys) { phys = prekernel_alloc(kernel->size, PAGE_SIZE, MMAP_TYPE_BOOT_RESERVED); }
    if (!phys) { prekernel_panic("could not allocate %#lx bytes for the kernel image", kernel->size); }

    kernel->phys_base = phys;

    prekernel_memset((void *) phys, 0, kernel->size);

    for (u16 i = 0; i < ehdr->e_phnum; ++i) {
        const Elf64_Phdr *ph = &phdrs[i];

        if (ph->p_type != PT_LOAD || ph->p_memsz == 0) { continue; }
        prekernel_memcpy((void *) (phys + (ph->p_vaddr - lo)), __kernel_blob_start + ph->p_offset, ph->p_filesz);
    }

    // TODO: minor, KASLR - apply the kernel's relocations once virt_base can differ from link_base

    prekernel_dbg("prekernel: kernel [%#lx - %#lx] loaded at [%#lx - %#lx], entry %#lx\n",
                  kernel->virt_base,
                  kernel->virt_base + kernel->size,
                  kernel->phys_base,
                  kernel->phys_base + kernel->size,
                  kernel->entry);
}
