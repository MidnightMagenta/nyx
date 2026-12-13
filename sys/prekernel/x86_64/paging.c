#include <prekernel/arch.h>
#include <prekernel/prekernel.h>

#include <sys/mem_units.h>
#include <sys/types.h>

#include <asi/page.h>
#include <asi/setupdata.h>

#define PTE_PRESENT   (1ull << 0)
#define PTE_RW        (1ull << 1)
#define PTE_PS        (1ull << 7)
#define PTE_ADDR_MASK 0x000FFFFFFFFFF000ull

#define PTE_TABLE_FLAGS (PTE_PRESENT | PTE_RW)

#define LARGE_PAGE_SIZE (2 * MiB)

#define PML4_IDX(a) (((a) >> 39) & 0x1FF)
#define PDPT_IDX(a) (((a) >> 30) & 0x1FF)
#define PD_IDX(a)   (((a) >> 21) & 0x1FF)
#define PT_IDX(a)   (((a) >> 12) & 0x1FF)

static u64 *prekernel_pgtable_alloc() {
    phys_addr_t table = prekernel_alloc(PAGE_SIZE, PAGE_SIZE, MMAP_TYPE_BOOT_RECLAIM);

    if (!table) { prekernel_panic("out of memory for page tables"); }
    prekernel_memset((void *) table, 0, PAGE_SIZE);
    return (u64 *) table;
}

static u64 *prekernel_pgtable_next(u64 *table, u64 idx) {
    if (!(table[idx] & PTE_PRESENT)) { table[idx] = (u64) prekernel_pgtable_alloc() | PTE_TABLE_FLAGS; }
    return (u64 *) (table[idx] & PTE_ADDR_MASK);
}

void *prekernel_arch_pgtable_create() {
    return prekernel_pgtable_alloc();
}

void prekernel_arch_map(void *pgtable, phys_addr_t paddr, virt_addr_t vaddr, u64 size) {
    if ((paddr | vaddr | size) & (PAGE_SIZE - 1)) {
        prekernel_panic("unaligned mapping %#lx -> %#lx (%#lx bytes)", vaddr, paddr, size);
    }

    while (size) {
        u64 *pdpt = prekernel_pgtable_next(pgtable, PML4_IDX(vaddr));
        u64 *pd   = prekernel_pgtable_next(pdpt, PDPT_IDX(vaddr));
        u64 *pde  = &pd[PD_IDX(vaddr)];
        u64 *pte;

        if (!((paddr | vaddr) & (LARGE_PAGE_SIZE - 1)) && size >= LARGE_PAGE_SIZE && !(*pde & PTE_PRESENT)) {
            *pde = paddr | PTE_TABLE_FLAGS | PTE_PS;
            paddr += LARGE_PAGE_SIZE;
            vaddr += LARGE_PAGE_SIZE;
            size -= LARGE_PAGE_SIZE;
            continue;
        }

        if (*pde & PTE_PS) {
            if ((*pde & PTE_ADDR_MASK) + (vaddr & (LARGE_PAGE_SIZE - 1)) != paddr) {
                prekernel_panic("conflicting mapping at %#lx", vaddr);
            }
        } else {
            pte = &prekernel_pgtable_next(pd, PD_IDX(vaddr))[PT_IDX(vaddr)];
            if ((*pte & PTE_PRESENT) && (*pte & PTE_ADDR_MASK) != paddr) {
                prekernel_panic("conflicting mapping at %#lx", vaddr);
            }
            *pte = paddr | PTE_TABLE_FLAGS;
        }

        paddr += PAGE_SIZE;
        vaddr += PAGE_SIZE;
        size -= PAGE_SIZE;
    }
}
