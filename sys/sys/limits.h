#ifndef _NYX_LIMITS_H
#define _NYX_LIMITS_H

#include <asi/limits.h>
#include <sys/uapi/nyx/limits.h>

#define PATH_MAX __KERNEL_PATH_MAX
#define NAME_MAX __KERNEL_NAME_MAX
#define OFF_MAX  __KERNEL_OFF_MAX
#define ARG_MAX  __KERNEL_ARG_MAX

#endif
