#ifndef _NYX_EXEC_H
#define _NYX_EXEC_H

#include <sys/list.h>
#include <sys/proc.h>
#include <sys/stddef.h>
#include <sys/types.h>
#include <sys/uio.h>
#include <sys/vfs.h>

struct args {
    char  *buf;
    size_t start, end;
    size_t argc, envc;
};

#define __EXEC_HDR_MAX_LEN 256

struct exec_ctx {
    struct file *ex_file;
    struct args  ex_args;
    char         ex_hdr[__EXEC_HDR_MAX_LEN];
    size_t       ex_hdr_len;
    char         ex_name[PROC_NAME_LEN];

    struct vmspace *ex_newvm;
    virt_addr_t     ex_entry;
    virt_addr_t     ex_stack;
};

enum { EXEC_DONE = 0, EXEC_AGAIN = 1 };

struct binfmt {
    int (*bf_load)(struct exec_ctx *);
};

int do_exec(struct exec_ctx *ctx);
int __kern_execve(const char *path, const char *const argv[], const char *const envp[], enum uio_seg seg);
int kern_execve(const char *path, const char *const argv[], const char *const envp[]);

#endif
