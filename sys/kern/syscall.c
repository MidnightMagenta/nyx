#include <sys/kernel.h>
#include <sys/stddef.h>
#include <sys/syscall.h>
#include <sys/types.h>
#include <sys/uapi/nyx/syscall.h>

syscall_fn syscall_table[] = {
        [SYS_read]    = sys_read,
        [SYS_write]   = sys_write,
        [SYS_open]    = sys_open,
        [SYS_close]   = sys_close,
        [SYS_dup]     = sys_dup,
        [SYS_fork]    = sys_fork,
        [SYS_vfork]   = sys_vfork,
        [SYS_exit]    = sys_exit,
        [SYS_waitpid] = sys_waitpid,
        [SYS_mmap]    = sys_mmap,
        [SYS_munmap]  = sys_munmap,
        [SYS_execve]  = sys_execve,
};

size_t syscall_table_size = ARRAY_SIZE(syscall_table);
