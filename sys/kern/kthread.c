#include <sys/kthread.h>
#include <sys/proc.h>
#include <sys/string.h>

#include <asi/bug.h>

extern struct thread proc0;

int kthread_create(void (*entry)(void *), void *arg, const char *name) {
    int            res;
    struct thread *t;

    if ((res = do_fork(&proc0, FORK_NOZOMBIE | FORK_SHAREVM | FORK_SHAREFD, entry, arg, NULL, &t))) { return res; }

    strncpy(t->t_proc->p_name, name, PROC_NAME_LEN - 1);
    t->t_proc->p_name[PROC_NAME_LEN - 1] = '\0';
    return 0;
}

void kthread_exit() {
    BUG();
}
