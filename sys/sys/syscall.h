#ifndef _NYX_SYSCALL_H
#define _NYX_SYSCALL_H

#include <sys/kernel.h>
#include <sys/proc.h>
#include <sys/stddef.h>
#include <sys/types.h>

struct syscall_args {
    unsigned long arg1, arg2, arg3, arg4, arg5, arg6;
};

typedef int (*syscall_fn)(struct thread *, struct syscall_args *, register_t *);

extern syscall_fn syscall_table[];
extern size_t     syscall_table_size;

#define DECLARE_SYSCALL(name) int name(struct thread *, struct syscall_args *, register_t *)

DECLARE_SYSCALL(sys_read);
DECLARE_SYSCALL(sys_write);
DECLARE_SYSCALL(sys_open);
DECLARE_SYSCALL(sys_close);
DECLARE_SYSCALL(sys_dup);
DECLARE_SYSCALL(sys_fork);
DECLARE_SYSCALL(sys_vfork);
DECLARE_SYSCALL(sys_exit);
DECLARE_SYSCALL(sys_waitpid);
DECLARE_SYSCALL(sys_mmap);
DECLARE_SYSCALL(sys_munmap);
DECLARE_SYSCALL(sys_execve);

#endif
