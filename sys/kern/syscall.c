#include <sys/kernel.h>
#include <sys/stddef.h>
#include <sys/syscall.h>
#include <sys/types.h>
#include <sys/uapi/syscall.h>

struct thread;

#define EXTERN_SYSCALL(name) extern int name(struct thread *, struct syscall_args *, register_t *)

EXTERN_SYSCALL(sys_read);
EXTERN_SYSCALL(sys_write);
EXTERN_SYSCALL(sys_open);
EXTERN_SYSCALL(sys_close);
EXTERN_SYSCALL(sys_dup);
EXTERN_SYSCALL(sys_fork);
EXTERN_SYSCALL(sys_vfork);
EXTERN_SYSCALL(sys_exit);
EXTERN_SYSCALL(sys_wait3);
EXTERN_SYSCALL(sys_mmap);
EXTERN_SYSCALL(sys_munmap);
EXTERN_SYSCALL(sys_execve);

syscall_fn syscall_table[] = {
        [SYS_read]   = sys_read,
        [SYS_write]  = sys_write,
        [SYS_open]   = sys_open,
        [SYS_close]  = sys_close,
        [SYS_dup]    = sys_dup,
        [SYS_fork]   = sys_fork,
        [SYS_vfork]  = sys_vfork,
        [SYS_exit]   = sys_exit,
        [SYS_wait]   = sys_wait3,
        [SYS_mmap]   = sys_mmap,
        [SYS_munmap] = sys_munmap,
        [SYS_execve] = sys_execve,
};

size_t syscall_table_size = ARRAY_SIZE(syscall_table);
