#ifndef _SYS_UAPI_NYX_RESOURCE_H
#define _SYS_UAPI_NYX_RESOURCE_H

#include <uapi/asi/nyx/types.h>

typedef __kernel_size_t rlimit_t;

struct rlimit {
    rlimit_t rlim_cur;
    rlimit_t rlim_max;
};

#define RLIM_INFINITY (~((rlimit_t) 0))

enum {
    RLIMIT_AS     = 0,
    RLIMIT_DATA   = 1,
    RLIMIT_NOFILE = 2,
    RLIMIT_NPROC  = 3,
    RLIMIT_STACK  = 4,
    RLIM_NLIMITS,
};

#endif
