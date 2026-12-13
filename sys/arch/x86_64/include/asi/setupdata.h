#ifndef _ASI_SETUPDATA_H
#define _ASI_SETUPDATA_H

#include <sys/compiler.h>
#include <sys/types.h>

/* Ordering of values within this enum wull have impact on the order
 * of type precedense in mmap_sanitise() when resolving overlaps */
enum mmap_type {
    MMAP_TYPE_INVALID = 0, /* this mmap type is not guaranteed to be in the direct map */
    MMAP_TYPE_RAM,
    MMAP_TYPE_BOOT_RECLAIM,
    MMAP_TYPE_BOOT_RESERVED,
    MMAP_TYPE_ACPI_RECLAIM,
    MMAP_TYPE_ACPI_NVS,
    /* mmap types below this are not guranteed to be in the direct map */
    MMAP_TYPE_RESERVED,
    MMAP_TYPE_BAD,
    MMAP_NR_TYPES,
};

/* mmap_type_t set to u32 to guarantee fixed width across compilers.
 * Valid values defined by enum mmap_type */
typedef u32 mmap_type_t;

struct mmap_entry {
    u64         addr;
    u64         size;
    mmap_type_t type;
} __packed;

#ifndef __PREKERNEL__

/* firmware memory maps usually have < 32 entries. 128 max entries
 * chosen conservatively */
#define MMAP_MAX_ENTRIES 128

struct mmap_map {
    _Alignas(_Alignof(u64)) u64 nr_entries;
    struct mmap_entry map[MMAP_MAX_ENTRIES];
} __packed;

#endif

#endif
