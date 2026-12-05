#ifndef _SYS_RESOURCE_H
#define _SYS_RESOURCE_H

#include <sys/mem_units.h>
#include <sys/uapi/nyx/resource.h>

#define RLIMIT_STACK_DEFAULT_BYTES (CONFIG_RLIMIT_STACK_DEFAULT_KIB * 1024)
#define STACK_INITIAL_BYTES        (CONFIG_STACK_INITIAL_KIB * 1024)

extern const struct rlimit rlim_init_limits[RLIM_NLIMITS];

#endif
