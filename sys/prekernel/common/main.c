#include <prekernel/arch.h>
#include <prekernel/prekernel.h>
#include <prekernel/proto.h>

#include <sys/align.h>
#include <sys/compiler.h>
#include <sys/stddef.h>
#include <sys/types.h>

#include <asi/bootparam.h>
#include <asi/memory.h>
#include <asi/page.h>
#include <asi/setupdata.h>

/* ACPI requires the RSDP to be 16 byte aligned */
#define RSDP_ALIGN 16

/*
 * boot_params, the command line and the RSDP share a single allocation:
 *  [struct boot_params][cmdline\0][pad][rsdp]
 */
static struct boot_params *prekernel_setup_bootparams(void *arg, const struct prekernel_kernel *kernel) {
    struct boot_params *bp;
    const char         *cmdline     = NULL;
    const void         *rsdp        = NULL;
    size_t              cmdline_len = 0;
    size_t              rsdp_size   = 0;
    u64                 cmdline_off, rsdp_off, size, initramfs_size;
    phys_addr_t         base, initramfs_base;

    cmdline_off = sizeof(*bp);
    if (prekernel_proto_get_cmdline(arg, &cmdline, &cmdline_len) != 0) { cmdline = NULL; }

    rsdp_off = ALIGN_UP(cmdline_off + (cmdline ? cmdline_len + 1 : 0), RSDP_ALIGN);
    if (prekernel_proto_get_rsdp(arg, &rsdp, &rsdp_size) != 0) { rsdp = NULL; }

    size = PG_ALIGN_UP(rsdp_off + (rsdp ? rsdp_size : 0));
    base = prekernel_alloc(size, PAGE_SIZE, MMAP_TYPE_BOOT_RECLAIM);
    if (!base) { prekernel_panic("could not allocate boot_params"); }

    bp = (struct boot_params *) base;
    prekernel_memset(bp, 0, size);

    bp->version          = BP_VERSION_2;
    bp->size             = (u32) size;
    bp->kernel_load_base = kernel->phys_base;

    if (cmdline) {
        prekernel_memcpy((void *) (base + cmdline_off), cmdline, cmdline_len);
        bp->cmdline_addr = base + cmdline_off;
        bp->cmdline_size = cmdline_len;
        prekernel_dbg("prekernel: command line \"%s\"\n", (const char *) bp->cmdline_addr);
    }

    if (rsdp) {
        prekernel_memcpy((void *) (base + rsdp_off), rsdp, rsdp_size);
        bp->rsdp_addr = base + rsdp_off;
    } else {
        prekernel_printf("prekernel: no ACPI RSDP provided\n");
    }

    if (prekernel_proto_get_initramfs(arg, &initramfs_base, &initramfs_size) == 0) {
        bp->initramfs_base = initramfs_base;
        bp->initramfs_size = initramfs_size;
        prekernel_mem_mark(PG_ALIGN_DN(initramfs_base),
                           PG_ALIGN_UP(initramfs_base + initramfs_size) - PG_ALIGN_DN(initramfs_base),
                           MMAP_TYPE_BOOT_RESERVED);
        prekernel_dbg("prekernel: initramfs at [%#lx - %#lx]\n", initramfs_base, initramfs_base + initramfs_size);
    } else {
        prekernel_printf("prekernel: no initramfs provided\n");
    }

    return bp;
}

static void *prekernel_setup_pgtable(void *arg, const struct prekernel_kernel *kernel) {
    struct mmap_entry entry;
    u64               cursor = 0;
    void             *pgtable;
    phys_addr_t       start, end;

    pgtable = prekernel_arch_pgtable_create();

    while (prekernel_proto_next_mmap(arg, &cursor, &entry)) {
        if (entry.type == MMAP_TYPE_INVALID || entry.type >= MMAP_TYPE_RESERVED || entry.size == 0) { continue; }

        start = PG_ALIGN_DN(entry.addr);
        end   = PG_ALIGN_UP(entry.addr + entry.size);
        prekernel_arch_map(pgtable, start, start, end - start);
        prekernel_arch_map(pgtable, start, ARCH_DIRECT_MAP_BASE + start, end - start);
    }

    start = PG_ALIGN_DN((phys_addr_t) __prekernel_start);
    end   = PG_ALIGN_UP((phys_addr_t) __prekernel_end);
    prekernel_arch_map(pgtable, start, start, end - start);

    prekernel_arch_map(pgtable, kernel->phys_base, kernel->virt_base, kernel->size);

    return pgtable;
}

static void prekernel_setup_mmap(void *arg, struct boot_params *bp) {
    struct mmap_entry *map;
    struct mmap_entry  entry;
    phys_addr_t        map_base;
    size_t             nr_firmware, max, nr;
    u64                cursor;

    nr_firmware = 0;
    cursor      = 0;
    while (prekernel_proto_next_mmap(arg, &cursor, &entry)) { nr_firmware++; }

    max      = nr_firmware + prekernel_mem_nr_marked() + 1;
    map_base = prekernel_alloc(max * sizeof(*map), PAGE_SIZE, MMAP_TYPE_BOOT_RECLAIM);
    if (!map_base) { prekernel_panic("could not allocate the memory map"); }

    map    = (struct mmap_entry *) map_base;
    nr     = 0;
    cursor = 0;
    while (nr < nr_firmware && prekernel_proto_next_mmap(arg, &cursor, &map[nr])) { nr++; }
    nr += prekernel_mem_get_marked(&map[nr], max - nr);

    bp->mmap_addr       = map_base;
    bp->mmap_nr_entries = nr;
}

void __noreturn prekernel_main(void *arg) {
    struct prekernel_kernel kernel;
    struct boot_params     *bp;
    void                   *pgtable;

    prekernel_arch_console_init();
    prekernel_dbg("prekernel: running at %p\n", __prekernel_start);

    prekernel_mem_init(arg);
    prekernel_load_kernel(&kernel);

    bp      = prekernel_setup_bootparams(arg, &kernel);
    pgtable = prekernel_setup_pgtable(arg, &kernel);

    /* after this point memory allocations are illegal */
    prekernel_setup_mmap(arg, bp);

    prekernel_arch_enter_kernel(pgtable, kernel.entry, (phys_addr_t) bp);
}
