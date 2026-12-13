#ifndef _ASI_BOOT_H
#define _ASI_BOOT_H

#include <sys/compiler.h>
#include <sys/types.h>

#include <asi/setupdata.h>

#define BP_VERSION_NONE 0
#define BP_VERSION_1    1
#define BP_VERSION_2    2

/* All addresses are physical. Every region referenced from boot_params is
 * covered by a non RAM entry of the memory map, so the kernel can rely on it
 * not being clobbered until it decides to reclaim it */
struct boot_params {
    u32 version;          /* 0x00 */
    u32 size;             /* 0x04 */
    u64 mmap_addr;        /* 0x08 - array of struct mmap_entry */
    u64 mmap_nr_entries;  /* 0x10 */
    u64 kernel_load_base; /* 0x18 */
    u64 initramfs_base;   /* 0x20 */
    u64 initramfs_size;   /* 0x28 */
    u64 cmdline_addr;     /* 0x30 - NUL terminated string, 0 if not present */
    u64 cmdline_size;     /* 0x38 - not including the NUL terminator */
    u64 rsdp_addr;        /* 0x40 - copy of the ACPI RSDP, 0 if not present */
} __packed;

#ifndef __PREKERNEL__

#include <asi/address.h>
#include <asi/mmap.h>

extern struct boot_params *bootparams;

#define bootparams_virt()   ((struct boot_params *) __va(bootparams))
#define get_initramfs()     ((void *) bootparams_virt()->initramfs_base)
#define get_initramfs_len() (bootparams_virt()->initramfs_size)

#endif

#endif
