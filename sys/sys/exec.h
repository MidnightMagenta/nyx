#ifndef _NYX_EXEC_H
#define _NYX_EXEC_H

#include <sys/list.h>
#include <sys/proc.h>
#include <sys/stddef.h>
#include <sys/types.h>
#include <sys/uio.h>
#include <sys/vfs.h>

#define EXEC_HDR_MAX_LEN 256

struct args {
    char  *buf;
    size_t start, end;
    size_t argc, envc;
};

struct binprm {
    struct thread *bp_thrd;
    struct args   *bp_args;
    const char    *bp_filename; // path as passed to execve()
    const char    *bp_path;     // path of the file currently being loaded
    struct file   *bp_file;     // file currently being loaded
    char           bp_hdr[EXEC_HDR_MAX_LEN];
    size_t         bp_hdr_len;
    char           bp_interp[EXEC_HDR_MAX_LEN];

    struct vmspace *bp_newvm;
    virt_addr_t     bp_entry;
    virt_addr_t     bp_stackp;
};

/*
 * bf_load() returns:
 *     EXEC_READY      - bp_newvm, bp_entry and bp_stackp are set up, the image can be committed
 *     EXEC_AGAIN      - bp_file has been replaced (e.g. by an interpreter), the search starts over
 *     EXEC_NOTBINFMT  - the file is not in this format, try the next one
 *     negative errno  - the file is in this format, but could not be loaded
 */
enum { EXEC_READY = 0, EXEC_AGAIN = 1, EXEC_NOTBINFMT = 2 };

struct binfmt {
    struct list_head bf_list;
    const char      *bf_name;
    int              (*bf_load)(struct binprm *);
};

void register_binfmt(struct binfmt *bf);

int  exec_open(const char *path, struct file **out);
int  exec_replace_file(struct binprm *bp, const char *path);
void args_remove_arg0(struct args *a);
int  args_prepend(struct args *a, const char *s);

int kern_execve(const char *path, const char *const argv[], const char *const envp[]);

#endif
