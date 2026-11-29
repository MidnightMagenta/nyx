#include <sys/current.h>
#include <sys/elf.h>
#include <sys/errno.h>
#include <sys/exec.h>
#include <sys/fcntl.h>
#include <sys/filedesc.h>
#include <sys/kernel.h>
#include <sys/mm/kmalloc.h>
#include <sys/mm/mm_types.h>
#include <sys/mm/vmspace.h>
#include <sys/proc.h>
#include <sys/stat.h>
#include <sys/string.h>
#include <sys/types.h>
#include <sys/uio.h>
#include <sys/vfs.h>

#include <asi/bug.h>
#include <asi/system.h>

DEFINE_SUBSYS_LOG(exec_log, "exec", CONFIG_EXEC_LOG_LEVEL);

static const struct binfmt *binformats[] = {};

#define EXEC_MAX_DEPTH 5

#define ARG_HEADROOM (8 * 1024)
#define ARG_LIMIT    (ARG_MAX - ARG_HEADROOM)

static inline int init_args(struct args *a) {
    a->buf = kmalloc(ARG_MAX, M_SLEEPOK);
    if (!a->buf) { return -ENOMEM; }
    memset(a->buf, 0, ARG_MAX);
    a->start = ARG_HEADROOM;
    a->end   = ARG_HEADROOM;
    a->argc  = 0;
    a->envc  = 0;
    return 0;
}

static inline void free_args(struct args *a) {
    kfree(a->buf);
}

static int read_header(struct exec_ctx *ctx) {
    struct inode *inode;
    ssize_t       n;

    inode = f_inode(ctx->ex_file);
    if (!S_ISREG(inode->i_mode) || inode->i_size < 0) { return -ENOEXEC; }

    n = vfs_pread(ctx->ex_file, ctx->ex_hdr, __EXEC_HDR_MAX_LEN, 0);
    if (n <= 0) { return -ENOEXEC; }
    ctx->ex_hdr_len = n;
    return 0;
}

extern void arch_exec_commit(struct exec_ctx *ctx, struct thread *t);

static void exec_commit(struct exec_ctx *ctx) {
    struct thread  *t = current();
    struct process *p = t->t_proc;

    // TODO: kill all threads except current
    BUG_ON(refcount_get(&p->p_live_thrd_cnt) != 1);

    fdexec(p);
    vmspace_put(p->p_mm);
    p->p_mm = ctx->ex_newvm;
    memcpy(p->p_name, ctx->ex_name, PROC_NAME_LEN);
    arch_exec_commit(ctx, t);
}

int do_exec(struct exec_ctx *ctx) {
    int res = 0;
    for (int i = 0; i < EXEC_MAX_DEPTH; i++) {
        if ((res = read_header(ctx))) { return res; }

        res = -ENOEXEC;
        for (size_t i = 0; i < ARRAY_SIZE(binformats); i++) {
            BUG_ON(!binformats[i]);
            BUG_ON(!binformats[i]->bf_load);
            res = binformats[i]->bf_load(ctx);
        }
        if (res < 0) { return res; }
        if (res == EXEC_DONE) {
            exec_commit(ctx);
            return 0;
        }

        BUG_ON(res != EXEC_AGAIN);
    }
    return -ELOOP;
}

static inline int fetch_ptr(const char **dst, const char *const *src, enum uio_seg seg) {
    if (seg == UIO_USERSPACE) { return copyin(dst, src, sizeof(*dst)); }
    *dst = *src;
    return 0;
}

static inline int fetch_str(const char *dst, const char *src, size_t room, size_t *done, enum uio_seg seg) {
    if (seg == UIO_USERSPACE) { return copyinstr((void *) dst, src, room, done); }
    size_t len = strnlen(src, room);
    if (len < room) { memcpy((void *) dst, src, len + 1); }
    *done = len;
    return 0;
}

static int copy_args(struct args *a, const char *const *uvec, size_t *count, enum uio_seg seg) {
    int res;
    if (!uvec) { return 0; }

    for (size_t i = 0;; i++) {
        const char *ustr;
        size_t      used, room, len;
        if ((res = fetch_ptr(&ustr, &uvec[i], seg))) { return res; }
        if (!ustr) { return 0; }

        used = a->end - ARG_HEADROOM + (a->argc + a->envc + 1) * sizeof(char *);
        if (used >= ARG_LIMIT) { return -E2BIG; }
        room = ARG_LIMIT - used;

        if ((res = fetch_str(a->buf + a->end, ustr, room, &len, seg))) { return res; }
        if (len == room) { return -E2BIG; }
        a->end += len + 1;
        (*count)++;
    }
}

int __kern_execve(const char *path, const char *const argv[], const char *const envp[], enum uio_seg seg) {
    struct exec_ctx ectx;
    const char     *last, *name;
    int             res = 0;

    if ((res = init_args(&ectx.ex_args))) { return res; }
    if ((res = copy_args(&ectx.ex_args, argv, &ectx.ex_args.argc, seg))) { goto fail_args; }
    if ((res = copy_args(&ectx.ex_args, envp, &ectx.ex_args.envc, seg))) { goto fail_args; }

    if ((res = vfs_open(NULL, path, O_RDONLY, 0, &ectx.ex_file))) { goto fail_args; }

    last = strrchr(path, '/');
    name = last ? last + 1 : path;
    strncpy(ectx.ex_name, name, PROC_NAME_LEN - 1);
    ectx.ex_name[PROC_NAME_LEN - 1] = '\0';

    res = do_exec(&ectx);

    fput(ectx.ex_file);
fail_args:
    free_args(&ectx.ex_args);
    return res;
}

int kern_execve(const char *path, const char *const argv[], const char *const envp[]) {
    return __kern_execve(path, argv, envp, UIO_SYSSPACE);
}
