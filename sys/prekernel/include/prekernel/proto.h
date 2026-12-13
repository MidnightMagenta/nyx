#ifndef _PREKERNEL_PROTO_H
#define _PREKERNEL_PROTO_H

#define PREKERNEL_STACK_SIZE 0x4000

#ifndef __ASSEMBLY__

#include <sys/stddef.h>
#include <sys/types.h>

#include <asi/setupdata.h>

/*
 * Boot protocol interface.
 *
 * The protocol code owns the image entry point. It is responsible for
 * providing at least PREKERNEL_STACK_SIZE bytes of stack, and for handing
 * control to the arch code in the state the arch code documents, along with
 * an opaque argument. That argument is passed unchanged to prekernel_main(),
 * and from there back into each of the helpers below, so they can locate the
 * protocol's boot information.
 *
 * The protocol code is expected to run on identity mapped memory.
 *
 * Iterating helpers take a cursor, which must be 0 on the first call, and is
 * only ever interpreted by the protocol code. They return 1 while an entry was
 * produced and 0 once there are no more entries.
 */

/* firmware memory map, translated to the kernel's memory types */
int prekernel_proto_next_mmap(void *arg, u64 *cursor, struct mmap_entry *entry);

/*
 * Memory that is usable according to the firmware memory map, but is
 * occupied by data the protocol handed over (boot information, modules,
 * ...), and must not be allocated by the prekernel.
 */
int prekernel_proto_next_reserved(void *arg, u64 *cursor, phys_addr_t *base, u64 *size);

/*
 * The getters below return 0 and fill out their arguments if the information
 * is present, and a non zero value otherwise.
 */
int prekernel_proto_get_cmdline(void *arg, const char **cmdline, size_t *len);
int prekernel_proto_get_rsdp(void *arg, const void **rsdp, size_t *size);
int prekernel_proto_get_initramfs(void *arg, phys_addr_t *base, u64 *size);

#endif

#endif
