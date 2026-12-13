#include <asi/errno.h>
#include <ulib_stddef.h>
#include <ulib_stdio.h>
#include <ulib_syscall.h>

void main(int argc, char **argv, char **envp) {
    for (int i = 0; i < argc; i++) { printf("%s\n", argv[i]); }
    for (int i = 0;; i++) {
        if (!envp[i]) { break; }
        printf("%s\n", envp[i]);
    }

    if (!sys_fork()) { sys_execve("/sbin/regtest", NULL, NULL); }

    while (1) {
        if (sys_waitpid(-1, NULL, 0) == -ECHILD) {
            while (1) {} // TODO: wait on SIGCHILD prefetably
        }
    }

    while (1) {}
}
