#include <internal/compiler.h>
#include <nyx/syscall.h>
#include <ulib_syscall.h>

sysret_t __used syscall0(sysarg_t n) {
    sysret_t ret;
    __asm__ volatile("syscall"
                     : "=a"(ret)
                     : "a"(n)
                     : "rcx", "r11", "memory");
    return ret;
}

sysret_t __used syscall1(sysarg_t n, sysarg_t a1) {
    sysret_t ret;
    __asm__ volatile("syscall"
                     : "=a"(ret)
                     : "a"(n), "D"(a1)
                     : "rcx", "r11", "memory");
    return ret;
}

sysret_t __used syscall2(sysarg_t n, sysarg_t a1, sysarg_t a2) {
    sysret_t ret;
    __asm__ volatile("syscall"
                     : "=a"(ret)
                     : "a"(n), "D"(a1), "S"(a2)
                     : "rcx", "r11", "memory");
    return ret;
}

sysret_t __used syscall3(sysarg_t n, sysarg_t a1, sysarg_t a2, sysarg_t a3) {
    sysret_t ret;
    __asm__ volatile("syscall"
                     : "=a"(ret)
                     : "a"(n), "D"(a1), "S"(a2), "d"(a3)
                     : "rcx", "r11", "memory");
    return ret;
}

sysret_t __used syscall4(sysarg_t n, sysarg_t a1, sysarg_t a2, sysarg_t a3, sysarg_t a4) {
    sysret_t          ret;
    register sysarg_t r10 __asm__("r10") = a4;
    __asm__ volatile("syscall"
                     : "=a"(ret)
                     : "a"(n), "D"(a1), "S"(a2), "d"(a3), "r"(r10)
                     : "rcx", "r11", "memory");
    return ret;
}

sysret_t __used syscall5(sysarg_t n, sysarg_t a1, sysarg_t a2, sysarg_t a3, sysarg_t a4, sysarg_t a5) {
    sysret_t          ret;
    register sysarg_t r10 __asm__("r10") = a4;
    register sysarg_t r8 __asm__("r8")   = a5;
    __asm__ volatile("syscall"
                     : "=a"(ret)
                     : "a"(n), "D"(a1), "S"(a2), "d"(a3), "r"(r10), "r"(r8)
                     : "rcx", "r11", "memory");
    return ret;
}

sysret_t __used syscall6(sysarg_t n, sysarg_t a1, sysarg_t a2, sysarg_t a3, sysarg_t a4, sysarg_t a5, sysarg_t a6) {
    sysret_t          ret;
    register sysarg_t r10 __asm__("r10") = a4;
    register sysarg_t r8 __asm__("r8")   = a5;
    register sysarg_t r9 __asm__("r9")   = a6;
    __asm__ volatile("syscall"
                     : "=a"(ret)
                     : "a"(n), "D"(a1), "S"(a2), "d"(a3), "r"(r10), "r"(r8), "r"(r9)
                     : "rcx", "r11", "memory");
    return ret;
}

long __used sys_read(int fd, char *buffer, unsigned long count) {
    return syscall3(SYS_read, fd, (sysarg_t) buffer, count);
}

long __used sys_write(int fd, const char *buffer, unsigned long count) {
    return syscall3(SYS_write, (sysarg_t) fd, (sysarg_t) buffer, (sysarg_t) count);
}

int __used sys_open(const char *path, int flags, int mode) {
    return syscall3(SYS_open, (sysarg_t) path, (sysarg_t) flags, (sysarg_t) mode);
}

int __used sys_close(int fd) {
    return syscall1(SYS_close, (sysarg_t) fd);
}

int __used sys_dup(int fd) {
    return syscall1(SYS_dup, (sysarg_t) fd);
}

int __used sys_fork() {
    return syscall0(SYS_fork);
}

int __used sys_vfork() {
    return syscall0(SYS_vfork);
}

void __used __noreturn sys_exit(int ecode) {
    syscall1(SYS_exit, (sysarg_t) ecode);
    __unreachable;
}

pid_t sys_waitpid(pid_t pid, int *stat_loc, int flags) {
    return syscall3(SYS_waitpid, (sysarg_t) pid, (sysarg_t) stat_loc, (sysarg_t) flags);
}

unsigned long __used sys_mmap(unsigned long addr, unsigned long len, int prot, int flags, int fd, long off) {
    return syscall6(SYS_mmap,
                    (sysarg_t) addr,
                    (sysarg_t) len,
                    (sysarg_t) prot,
                    (sysarg_t) flags,
                    (sysarg_t) fd,
                    (sysarg_t) off);
}

int __used sys_munmap(unsigned long addr, unsigned long len) {
    return syscall2(SYS_munmap, (sysarg_t) addr, (sysarg_t) len);
}

int __used sys_execve(const char *path, const char *argv[], const char *envp[]) {
    return syscall3(SYS_execve, (sysarg_t) path, (sysarg_t) argv, (sysarg_t) envp);
}
