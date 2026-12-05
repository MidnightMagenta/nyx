#include <sys/errno.h>
#include <sys/exec.h>
#include <sys/initcall.h>
#include <sys/string.h>

static inline bool is_blank(char c) {
    return c == ' ' || c == '\t';
}

static int binfmt_script_load(struct binprm *bp) {
    char *cp, *end, *interp, *arg = NULL;
    int   res;

    if (bp->bp_hdr_len < 2 || bp->bp_hdr[0] != '#' || bp->bp_hdr[1] != '!') { return EXEC_NOTBINFMT; }

    end = memchr(bp->bp_hdr, '\n', bp->bp_hdr_len);
    if (!end) { return -ENOEXEC; }
    *end = '\0';

    while (end > bp->bp_hdr + 2 && is_blank(end[-1])) { *--end = '\0'; }
    for (cp = bp->bp_hdr + 2; is_blank(*cp); cp++) {}
    if (*cp == '\0') { return -ENOEXEC; }

    interp = cp;
    for (; *cp && !is_blank(*cp); cp++) {}
    if (*cp) {
        *cp++ = '\0';
        for (; is_blank(*cp); cp++) {}
        if (*cp) { arg = cp; }
    }

    args_remove_arg0(bp->bp_args);
    if ((res = args_prepend(bp->bp_args, bp->bp_path))) { return res; }
    if (arg && (res = args_prepend(bp->bp_args, arg))) { return res; }
    if ((res = args_prepend(bp->bp_args, interp))) { return res; }

    strlcpy(bp->bp_interp, interp, sizeof(bp->bp_interp));
    if ((res = exec_replace_file(bp, bp->bp_interp))) { return res; }

    return EXEC_AGAIN;
}

static struct binfmt binfmt_script = {
        .bf_name = "script",
        .bf_load = binfmt_script_load,
};

DEFINE_INITCALL(binfmt_script_init) {
    register_binfmt(&binfmt_script);
}
