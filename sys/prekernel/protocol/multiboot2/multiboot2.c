#include <prekernel/multiboot2.h>
#include <prekernel/prekernel.h>
#include <prekernel/proto.h>

#include <sys/align.h>
#include <sys/stddef.h>
#include <sys/types.h>

#include <asi/setupdata.h>

/* arg is the physical address of the multiboot2 boot information */

#define mb2_tag_next(tag) ((const struct mb2_tag *) ((const u8 *) (tag) + ALIGN_UP((tag)->size, 8)))

static const struct mb2_tag *prekernel_mb2_find(void *arg, const struct mb2_tag *from, unsigned int type) {
    const struct mb2_info *info = arg;
    const u8              *end  = (const u8 *) info + info->total_size;
    const struct mb2_tag  *tag  = from ? mb2_tag_next(from) : (const struct mb2_tag *) (info + 1);

    while ((const u8 *) tag + sizeof(*tag) <= end && tag->type != MB2_TAG_END) {
        if (tag->type == type) { return tag; }
        tag = mb2_tag_next(tag);
    }

    return NULL;
}

static mmap_type_t prekernel_mb2_mmap_type(unsigned int type) {
    switch (type) {
        case MB2_MMAP_AVAILABLE:
            return MMAP_TYPE_RAM;
        case MB2_MMAP_ACPI_RECLAIMABLE:
            return MMAP_TYPE_ACPI_RECLAIM;
        case MB2_MMAP_NVS:
            return MMAP_TYPE_ACPI_NVS;
        case MB2_MMAP_BADRAM:
            return MMAP_TYPE_BAD;
        default:
            return MMAP_TYPE_RESERVED;
    }
}

/* cursor is the index of the next memory map entry */
int prekernel_proto_next_mmap(void *arg, u64 *cursor, struct mmap_entry *entry) {
    const struct mb2_tag_mmap   *mmap = (const struct mb2_tag_mmap *) prekernel_mb2_find(arg, NULL, MB2_TAG_MMAP);
    const struct mb2_mmap_entry *e;
    u64                          offset;

    if (!mmap || mmap->entry_size < sizeof(*e)) { return 0; }

    offset = offsetof(struct mb2_tag_mmap, entries) + *cursor * mmap->entry_size;
    if (offset + sizeof(*e) > mmap->size) { return 0; }

    e      = (const struct mb2_mmap_entry *) ((const u8 *) mmap + offset);
    *entry = (struct mmap_entry){e->addr, e->len, prekernel_mb2_mmap_type(e->type)};
    (*cursor)++;
    return 1;
}

/* cursor 0 is the boot information itself, cursor n is module n - 1 */
int prekernel_proto_next_reserved(void *arg, u64 *cursor, phys_addr_t *base, u64 *size) {
    const struct mb2_tag        *tag = NULL;
    const struct mb2_tag_module *mod;

    if (*cursor == 0) {
        *base = (phys_addr_t) arg;
        *size = ((const struct mb2_info *) arg)->total_size;
        (*cursor)++;
        return 1;
    }

    for (u64 i = 0; i < *cursor; ++i) {
        tag = prekernel_mb2_find(arg, tag, MB2_TAG_MODULE);
        if (!tag) { return 0; }
    }

    mod   = (const struct mb2_tag_module *) tag;
    *base = mod->mod_start;
    *size = mod->mod_end - mod->mod_start;
    (*cursor)++;
    return 1;
}

int prekernel_proto_get_cmdline(void *arg, const char **cmdline, size_t *len) {
    const struct mb2_tag_string *tag = (const struct mb2_tag_string *) prekernel_mb2_find(arg, NULL, MB2_TAG_CMDLINE);

    if (!tag) { return 1; }

    *cmdline = tag->str;
    *len     = prekernel_strlen(tag->str);
    return 0;
}

/* the RSDP is copied into the boot information, prefer the ACPI 2.0+ one */
int prekernel_proto_get_rsdp(void *arg, const void **rsdp, size_t *size) {
    const struct mb2_tag *tag = prekernel_mb2_find(arg, NULL, MB2_TAG_ACPI2);

    if (!tag) { tag = prekernel_mb2_find(arg, NULL, MB2_TAG_ACPI1); }
    if (!tag || tag->size <= sizeof(*tag)) { return 1; }

    *rsdp = tag + 1;
    *size = tag->size - sizeof(*tag);
    return 0;
}

int prekernel_proto_get_initramfs(void *arg, phys_addr_t *base, u64 *size) {
    const struct mb2_tag *tag = NULL;

    while ((tag = prekernel_mb2_find(arg, tag, MB2_TAG_MODULE))) {
        const struct mb2_tag_module *mod = (const struct mb2_tag_module *) tag;

        if (prekernel_strcmp((const char *) mod->str, "initramfs") != 0) { continue; }

        *base = mod->mod_start;
        *size = mod->mod_end - mod->mod_start;
        return 0;
    }

    return 1;
}
