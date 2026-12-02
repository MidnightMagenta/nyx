#ifndef _SYS_DIRENT_H
#define _SYS_DIRENT_H

#include <sys/stat.h>
#include <sys/uapi/nyx/dirent.h>

#define IFTODT(mode) (((mode) & S_IFMT) >> 12)
#define DTTOIF(type) ((type) << 12)

#endif
