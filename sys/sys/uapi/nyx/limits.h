#ifndef _SYS_UAPI_NYX_LIMITS_H
#define _SYS_UAPI_NYX_LIMITS_H

#include <sys/uapi/nyx/posix_types.h>

#define PATH_MAX 4096
#define NAME_MAX 255
#define OFF_MAX  ((off_t) (~0UL >> 1))
#define ARG_MAX  (128 * 1024)
#define PID_MAX  32768

#endif
