#ifndef _SYS_UAPI_NYX_FCNTL_H
#define _SYS_UAPI_NYX_FCNTL_H

#define O_RDONLY    0
#define O_WRONLY    1
#define O_RDWR      2
#define O_ACCMODE   3
#define O_CLOEXEC   (1 << 3)
#define O_CLOFORK   (1 << 4)
#define O_CREAT     (1 << 5)
#define O_EXCL      (1 << 6)
#define O_NOFOLLOW  (1 << 7)
#define O_TRUNC     (1 << 8)
#define O_APPEND    (1 << 9)
#define O_DIRECTORY (1 << 10)

#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2

#endif
