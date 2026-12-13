#ifndef _PREKERNEL_PREKERNEL_H
#define _PREKERNEL_PREKERNEL_H

#include <sys/compiler.h>
#include <sys/stdarg.h>
#include <sys/stddef.h>
#include <sys/types.h>

#include <asi/setupdata.h>

#ifdef CONFIG_DEBUG
#define prekernel_dbg(fmt, ...) prekernel_printf(fmt, ##__VA_ARGS__)
#else
#define prekernel_dbg(fmt, ...)
#endif

/* symbols defined by the prekernel linker script */
extern char __prekernel_start[];
extern char __prekernel_end[];
extern char __kernel_blob_start[];
extern char __kernel_blob_end[];

/*
 * Generic prekernel entry point. Called by the arch code once the CPU is in
 * the state the generic code expects. arg is owned by the protocol code and is
 * never interpreted by the generic code, it is only passed back to the
 * prekernel_proto_*() helpers.
 */
void __noreturn prekernel_main(void *arg);

/* called by the arch code before prekernel_main() */
void prekernel_relocate_self();

/* the kernel image, as placed in memory by prekernel_load_kernel() */
struct prekernel_kernel {
    phys_addr_t phys_base; /* physical address of the lowest loaded page */
    virt_addr_t virt_base; /* runtime virtual address of the lowest loaded page */
    virt_addr_t link_base; /* link time virtual address of the lowest loaded page */
    u64         size;      /* size of the loaded image, page aligned */
    virt_addr_t entry;     /* runtime virtual address of the entry point */
};

void prekernel_load_kernel(struct prekernel_kernel *kernel);

/*
 * Physical memory allocator. All allocations are page granular, and are
 * reported to the kernel in the memory map with the type given at allocation.
 * Returned memory is reachable through the identity map the prekernel runs
 * on.
 */
void        prekernel_mem_init(void *arg);
phys_addr_t prekernel_alloc(u64 size, u64 align, mmap_type_t type);
void        prekernel_mem_mark(phys_addr_t base, u64 size, mmap_type_t type);
size_t      prekernel_mem_nr_marked();
size_t      prekernel_mem_get_marked(struct mmap_entry *map, size_t max);

int             prekernel_vprintf(const char *fmt, va_list args);
int             prekernel_printf(const char *fmt, ...);
void __noreturn prekernel_panic(const char *fmt, ...);

void  *prekernel_memset(void *dest, int c, size_t len);
void  *prekernel_memcpy(void *dest, const void *src, size_t len);
void  *prekernel_memmove(void *dest, const void *src, size_t len);
int    prekernel_memcmp(const void *a, const void *b, size_t len);
size_t prekernel_strlen(const char *s);
int    prekernel_strcmp(const char *a, const char *b);

#endif
