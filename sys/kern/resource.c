#include <sys/mem_units.h>
#include <sys/resource.h>

const struct rlimit rlim_init_limits[RLIM_NLIMITS] = {
        [RLIMIT_AS]     = {RLIM_INFINITY, RLIM_INFINITY},
        [RLIMIT_DATA]   = {RLIM_INFINITY, RLIM_INFINITY},
        [RLIMIT_NOFILE] = {RLIM_INFINITY, RLIM_INFINITY},
        [RLIMIT_NPROC]  = {RLIM_INFINITY, RLIM_INFINITY},
        [RLIMIT_STACK]  = {CONFIG_RLIMIT_STACK_DEFAULT * KiB, RLIM_INFINITY},
};
