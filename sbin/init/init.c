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

    while (1) {
        if (sys_wait(-1, NULL) == -ECHILD) {
            while (1) {} // TODO: wait on SIGCHILD prefetably
        }
    }
}
