#ifndef ULIB_SYSCALL_H
#define ULIB_SYSCALL_H

#include <nyx/posix_types.h>

typedef long          sysret_t;
typedef unsigned long sysarg_t;

sysret_t syscall0(sysarg_t n);
sysret_t syscall1(sysarg_t n, sysarg_t a1);
sysret_t syscall2(sysarg_t n, sysarg_t a1, sysarg_t a2);
sysret_t syscall3(sysarg_t n, sysarg_t a1, sysarg_t a2, sysarg_t a3);
sysret_t syscall4(sysarg_t n, sysarg_t a1, sysarg_t a2, sysarg_t a3, sysarg_t a4);
sysret_t syscall5(sysarg_t n, sysarg_t a1, sysarg_t a2, sysarg_t a3, sysarg_t a4, sysarg_t a5);
sysret_t syscall6(sysarg_t n, sysarg_t a1, sysarg_t a2, sysarg_t a3, sysarg_t a4, sysarg_t a5, sysarg_t a6);

long                           sys_read(int fd, char *buffer, unsigned long count);
long                           sys_write(int fd, const char *buffer, unsigned long count);
int                            sys_open(const char *path, int flags, int mode);
int                            sys_close(int fd);
int                            sys_dup(int fd);
int                            sys_fork();
int                            sys_vfork();
void __attribute__((noreturn)) sys_exit(int ecode);
pid_t                          sys_waitpid(pid_t pid, int *stat_loc, int flags);
unsigned long                  sys_mmap(unsigned long addr, unsigned long len, int prot, int flags, int fd, long off);
int                            sys_munmap(unsigned long addr, unsigned long len);
int                            sys_execve(const char *path, const char *argv[], const char *envp[]);

#endif
