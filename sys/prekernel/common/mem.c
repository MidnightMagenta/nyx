#include <prekernel/arch.h>
#include <prekernel/prekernel.h>
#include <prekernel/proto.h>

#include <sys/align.h>
#include <sys/limits.h>
#include <sys/mem_units.h>
#include <sys/minmax.h>
#include <sys/stddef.h>
#include <sys/types.h>

#include <asi/page.h>
#include <asi/setupdata.h>

/* low memory is left alone, the kernel may have a use for it */
#define PREKERNEL_ALLOC_BASE (1 * MiB)

#define MAX_FREE_RANGES    128
#define MAX_MARKED_REGIONS 64

struct prekernel_range {
    phys_addr_t start;
    phys_addr_t end;
};

static struct prekernel_range free_ranges[MAX_FREE_RANGES];
static size_t                 nr_free_ranges;

static struct mmap_entry marked_regions[MAX_MARKED_REGIONS];
static size_t            nr_marked_regions;

static void prekernel_free_add(phys_addr_t start, phys_addr_t end) {
    size_t i, j;

    if (start >= end) { return; }

    for (i = 0; i < nr_free_ranges && free_ranges[i].end < start; ++i) {}

    for (j = i; j < nr_free_ranges && free_ranges[j].start <= end; ++j) {
        start = MIN(start, free_ranges[j].start);
        end   = MAX(end, free_ranges[j].end);
    }

    if (i == j) {
        if (nr_free_ranges >= MAX_FREE_RANGES) { prekernel_panic("too many free memory ranges"); }
        prekernel_memmove(&free_ranges[i + 1], &free_ranges[i], (nr_free_ranges - i) * sizeof(*free_ranges));
        nr_free_ranges++;
    } else if (j - i > 1) {
        prekernel_memmove(&free_ranges[i + 1], &free_ranges[j], (nr_free_ranges - j) * sizeof(*free_ranges));
        nr_free_ranges -= j - i - 1;
    }

    free_ranges[i] = (struct prekernel_range){start, end};
}

static void prekernel_free_remove(phys_addr_t start, phys_addr_t end) {
    size_t i = 0;

    while (i < nr_free_ranges) {
        struct prekernel_range *r = &free_ranges[i];

        if (end <= r->start || start >= r->end) {
            i++;
            continue;
        }

        if (start > r->start && end < r->end) {
            if (nr_free_ranges >= MAX_FREE_RANGES) { prekernel_panic("too many free memory ranges"); }
            prekernel_memmove(&free_ranges[i + 2], &free_ranges[i + 1], (nr_free_ranges - i - 1) * sizeof(*r));
            free_ranges[i + 1] = (struct prekernel_range){end, r->end};
            r->end             = start;
            nr_free_ranges++;
            return;
        }

        if (start > r->start) {
            r->end = start;
            i++;
            continue;
        }

        if (end < r->end) {
            r->start = end;
            i++;
            continue;
        }

        prekernel_memmove(r, r + 1, (nr_free_ranges - i - 1) * sizeof(*r));
        nr_free_ranges--;
    }
}

void prekernel_mem_init(void *arg) {
    struct mmap_entry entry;
    phys_addr_t       base;
    u64               size;
    u64               cursor;

    cursor = 0;
    while (prekernel_proto_next_mmap(arg, &cursor, &entry)) {
        if (entry.type != MMAP_TYPE_RAM) { continue; }
        prekernel_free_add(PG_ALIGN_UP(entry.addr), PG_ALIGN_DN(entry.addr + entry.size));
    }

    cursor = 0;
    while (prekernel_proto_next_mmap(arg, &cursor, &entry)) {
        if (entry.type == MMAP_TYPE_RAM) { continue; }
        prekernel_free_remove(PG_ALIGN_DN(entry.addr), PG_ALIGN_UP(entry.addr + entry.size));
    }

    prekernel_free_remove(0, PREKERNEL_ALLOC_BASE);
    prekernel_free_remove(PREKERNEL_ARCH_ALLOC_LIMIT, U64_MAX);
    prekernel_free_remove(PG_ALIGN_DN((phys_addr_t) __prekernel_start), PG_ALIGN_UP((phys_addr_t) __prekernel_end));

    cursor = 0;
    while (prekernel_proto_next_reserved(arg, &cursor, &base, &size)) {
        prekernel_free_remove(PG_ALIGN_DN(base), PG_ALIGN_UP(base + size));
    }

    if (nr_free_ranges == 0) { prekernel_panic("no usable memory"); }

    for (size_t i = 0; i < nr_free_ranges; ++i) {
        prekernel_dbg("prekernel: free memory [%#lx - %#lx]\n", free_ranges[i].start, free_ranges[i].end);
    }
}

/* returns 0 on failure */
phys_addr_t prekernel_alloc(u64 size, u64 align, mmap_type_t type) {
    size  = PG_ALIGN_UP(size);
    align = MAX(align, PAGE_SIZE);

    if (size == 0) { return 0; }

    for (size_t i = 0; i < nr_free_ranges; ++i) {
        phys_addr_t base = ALIGN_UP(free_ranges[i].start, align);

        if (base >= free_ranges[i].end || free_ranges[i].end - base < size) { continue; }

        prekernel_free_remove(base, base + size);
        prekernel_mem_mark(base, size, type);
        return base;
    }

    return 0;
}

void prekernel_mem_mark(phys_addr_t base, u64 size, mmap_type_t type) {
    for (size_t i = 0; i < nr_marked_regions; ++i) {
        struct mmap_entry *m = &marked_regions[i];

        if (m->type != type) { continue; }

        if (m->addr + m->size == base) {
            m->size += size;
            return;
        }

        if (base + size == m->addr) {
            m->addr = base;
            m->size += size;
            return;
        }
    }

    if (nr_marked_regions >= MAX_MARKED_REGIONS) { prekernel_panic("too many marked memory regions"); }
    marked_regions[nr_marked_regions++] = (struct mmap_entry){base, size, type};
}

size_t prekernel_mem_nr_marked() {
    return nr_marked_regions;
}

size_t prekernel_mem_get_marked(struct mmap_entry *map, size_t max) {
    size_t nr = MIN(max, nr_marked_regions);

    prekernel_memcpy(map, marked_regions, nr * sizeof(*map));
    return nr;
}
