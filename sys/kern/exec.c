#include <sys/current.h>
#include <sys/errno.h>
#include <sys/exec.h>
#include <sys/fcntl.h>
#include <sys/filedesc.h>
#include <sys/kernel.h>
#include <sys/limits.h>
#include <sys/list.h>
#include <sys/minmax.h>
#include <sys/mm/kmalloc.h>
#include <sys/mm/mm_types.h>
#include <sys/mm/vmspace.h>
#include <sys/proc.h>
#include <sys/stat.h>
#include <sys/string.h>
#include <sys/syscall.h>
#include <sys/types.h>
#include <sys/uio.h>
#include <sys/vfs.h>

#include <asi/bug.h>
#include <asi/exec.h>
#include <asi/irq.h>

DEFINE_SUBSYS_LOG(exec_log, "exec", CONFIG_EXEC_LOG_LEVEL);

#define EXEC_MAX_DEPTH 5

#define ARG_HEADROOM (8 * 1024)
#define ARG_LIMIT    (ARG_MAX - ARG_HEADROOM)

static LIST_HEAD(binfmt_list);

void register_binfmt(struct binfmt *bf) {
    BUG_ON(!bf || !bf->bf_load);
    list_add_tail(&bf->bf_list, &binfmt_list);
}

static inline size_t args_size(const struct args *a, size_t extra_bytes, size_t extra_ptrs) {
    return (a->end - a->start) + extra_bytes + (a->argc + a->envc + extra_ptrs + 2) * sizeof(word_t);
}

static inline int init_args(struct args *a) {
    a->buf = kmalloc(ARG_MAX, M_SLEEPOK);
    if (!a->buf) { return -ENOMEM; }
    a->start = ARG_HEADROOM;
    a->end   = ARG_HEADROOM;
    a->argc  = 0;
    a->envc  = 0;
    return 0;
}

static inline void free_args(struct args *a) {
    kfree(a->buf);
    a->buf = NULL;
}

static inline int fetch_ptr(const char **dst, const char *const *src, enum uio_seg seg) {
    if (seg == UIO_USERSPACE) { return copyin(dst, src, sizeof(*dst)); }
    *dst = *src;
    return 0;
}

static inline int fetch_str(char *dst, const char *src, size_t room, size_t *len, enum uio_seg seg) {
    int res;

    if (seg == UIO_USERSPACE) {
        res = copyinstr(dst, src, room, len);
        return res == -ENAMETOOLONG ? -E2BIG : res;
    }

    *len = strnlen(src, room) + 1;
    if (*len > room) { return -E2BIG; }
    memcpy(dst, src, *len);
    return 0;
}

static int copy_strings(struct args *a, const char *const *vec, size_t *count, enum uio_seg seg) {
    const char *str;
    size_t      used, room, len;
    int         res;

    if (!vec) { return 0; }

    for (size_t i = 0;; i++) {
        if ((res = fetch_ptr(&str, &vec[i], seg))) { return res; }
        if (!str) { return 0; }

        used = args_size(a, 0, 1);
        if (used >= ARG_LIMIT) { return -E2BIG; }
        room = MIN(ARG_LIMIT - used, ARG_MAX - a->end);

        if ((res = fetch_str(a->buf + a->end, str, room, &len, seg))) { return res; }
        a->end += len;
        (*count)++;
    }
}

static int read_args(struct args *a, const char *const *argv, const char *const *envp, enum uio_seg seg) {
    int res;

    if ((res = init_args(a))) { return res; }
    if ((res = copy_strings(a, argv, &a->argc, seg))) { goto fail; }
    if ((res = copy_strings(a, envp, &a->envc, seg))) { goto fail; }

    return 0;

fail:
    free_args(a);
    return res;
}

void args_remove_arg0(struct args *a) {
    if (!a->argc) { return; }
    a->start += strlen(a->buf + a->start) + 1;
    a->argc--;
}

int args_prepend(struct args *a, const char *s) {
    size_t len = strlen(s) + 1;

    if (len > a->start) { return -E2BIG; }
    if (args_size(a, len, 1) > ARG_LIMIT) { return -E2BIG; }

    a->start -= len;
    memcpy(a->buf + a->start, s, len);
    a->argc++;
    return 0;
}

int exec_open(const char *path, struct file **out) {
    struct inode *inode;
    struct file  *fp;
    int           res;

    if ((res = vfs_open(NULL, path, O_RDONLY, 0, &fp))) { return res; }

    inode = f_inode(fp);
    if (!S_ISREG(inode->i_mode) || inode->i_size < 0) {
        res = -EACCES;
        goto fail;
    }
    if (!(inode->i_mode & (S_IXUSR | S_IXGRP | S_IXOTH))) {
        res = -EACCES;
        goto fail;
    }

    *out = fp;
    return 0;

fail:
    fput(fp);
    return res;
}

int exec_replace_file(struct binprm *bp, const char *path) {
    struct file *fp;
    int          res;

    if ((res = exec_open(path, &fp))) { return res; }

    fput(bp->bp_file);
    bp->bp_file = fp;
    bp->bp_path = path;
    return 0;
}

static int read_header(struct binprm *bp) {
    ssize_t n;

    memset(bp->bp_hdr, 0, EXEC_HDR_MAX_LEN);
    n = vfs_pread(bp->bp_file, bp->bp_hdr, EXEC_HDR_MAX_LEN, 0);
    if (n < 0) { return n; }
    if (n == 0) { return -ENOEXEC; }

    bp->bp_hdr_len = n;
    return 0;
}

static int search_binfmt(struct binprm *bp) {
    struct binfmt *bf;
    int            res;

    list_for_each_entry(bf, &binfmt_list, bf_list) {
        res = bf->bf_load(bp);
        if (res != EXEC_NOTBINFMT) {
            pr_debug(exec_log, "%s: binfmt %s returned %d\n", bp->bp_path, bf->bf_name, res);
            return res;
        }
    }

    return -ENOEXEC;
}

static void exec_commit(struct binprm *bp) {
    struct process *p = bp->bp_thrd->t_proc;
    struct vmspace *oldvm;
    const char     *last;
    flags_t         flags;

    BUG_ON(bp->bp_thrd != current());
    // TODO: kill all threads except current
    BUG_ON(refcount_get(&p->p_live_thrd_cnt) != 1);

    flags   = arch_irq_save();
    oldvm   = p->p_mm;
    p->p_mm = bp->bp_newvm;
    vmspace_activate(p->p_mm);
    arch_irq_restore(flags);

    bp->bp_newvm = NULL;
    vmspace_put(oldvm);

    fdexec(p);

    last = strrchr(bp->bp_filename, '/');
    strlcpy(p->p_name, last ? last + 1 : bp->bp_filename, PROC_NAME_LEN);

    arch_exec_commit(bp);
}

static int do_execve(struct binprm *bp) {
    int res;

    if ((res = exec_open(bp->bp_filename, &bp->bp_file))) { return res; }
    bp->bp_path = bp->bp_filename;

    res = -ELOOP;
    for (int depth = 0; depth < EXEC_MAX_DEPTH; depth++) {
        if ((res = read_header(bp))) { break; }
        if ((res = search_binfmt(bp)) != EXEC_AGAIN) { break; }
        res = -ELOOP;
    }

    if (res == EXEC_READY) {
        exec_commit(bp);
    } else if (bp->bp_newvm) {
        vmspace_put(bp->bp_newvm);
        bp->bp_newvm = NULL;
    }

    fput(bp->bp_file);
    return res;
}

static int execve_common(struct thread     *t,
                         const char        *path,
                         const char *const *argv,
                         const char *const *envp,
                         enum uio_seg       seg) {
    struct binprm *bp;
    struct args    args;
    int            res;

    pr_debug(exec_log, "executing %s\n", path);

    bp = kmalloc(sizeof(*bp), M_SLEEPOK);
    if (!bp) { return -ENOMEM; }
    memset(bp, 0, sizeof(*bp));

    if ((res = read_args(&args, argv, envp, seg))) { goto out; }

    bp->bp_thrd     = t;
    bp->bp_args     = &args;
    bp->bp_filename = path;

    res = do_execve(bp);
    pr_debug(exec_log, "execve(%s) = %d\n", path, res);

    free_args(&args);
out:
    kfree(bp);
    return res;
}

int kern_execve(const char *path, const char *const argv[], const char *const envp[]) {
    return execve_common(current(), path, argv, envp, UIO_SYSSPACE);
}

int sys_execve(struct thread *t, struct syscall_args *args, register_t *retval) {
    char  *path;
    size_t len;
    int    res;

    path = kmalloc(PATH_MAX, M_SLEEPOK);
    if (!path) { return -ENOMEM; }

    res = copyinstr(path, (const char *) args->arg1, PATH_MAX, &len);
    if (!res) {
        res = execve_common(t, path, (const char *const *) args->arg2, (const char *const *) args->arg3, UIO_USERSPACE);
    }

    kfree(path);
    if (!res) { *retval = 0; }
    return res;
}
