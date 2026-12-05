#include <sys/auxv.h>
#include <sys/elf.h>
#include <sys/errno.h>
#include <sys/exec.h>
#include <sys/initcall.h>
#include <sys/kernel.h>
#include <sys/limits.h>
#include <sys/minmax.h>
#include <sys/mm/kmalloc.h>
#include <sys/mm/vmspace.h>
#include <sys/mman.h>
#include <sys/string.h>
#include <sys/tick.h>
#include <sys/vfs.h>

#include <asi/bug.h>
#include <asi/exec.h>
#include <asi/memory.h>
#include <asi/page.h>

#define MAX_PHDRS        64
#define ELF_AUXV_MAX     24
#define ELF_RANDOM_BYTES 16

DECLARE_SUBSYS_LOG(exec_log);
#define pr_fmt(f) "ELF: " f

struct elf_info {
    virt_addr_t phdr;
    size_t      phnum;
    virt_addr_t base;
    virt_addr_t entry;
};

static inline int elf_check_header(const elfhdr *hdr) {
    if (memcmp(hdr->e_ident, ELFMAG, SELFMAG) != 0) { return -ENOEXEC; }
    if (hdr->e_ident[EI_CLASS] != ELFCLASS) { return -ENOEXEC; }
    if (hdr->e_ident[EI_DATA] != ELFDATA) { return -ENOEXEC; }
    if (hdr->e_ident[EI_OSABI] != ELFOSABI_SYSV) { return -ENOEXEC; }
    if (hdr->e_ident[EI_VERSION] != EV_CURRENT || hdr->e_ident[EI_VERSION] != hdr->e_version) { return -ENOEXEC; }
    if (hdr->e_machine != ELFMACHINE) { return -ENOEXEC; }
    if (hdr->e_type != ET_EXEC && hdr->e_type != ET_DYN) { return -ENOEXEC; }
    if (hdr->e_phentsize != sizeof(elf_phdr)) { return -ENOEXEC; }
    if (hdr->e_phnum == 0 || hdr->e_phnum > MAX_PHDRS) { return -ENOEXEC; }

    return 0;
}

static int elf_read_phdrs(struct file *fp, const elfhdr *hdr, elf_phdr **out) {
    size_t    size = sizeof(elf_phdr) * hdr->e_phnum;
    elf_phdr *phdrs;
    ssize_t   n;

    if (hdr->e_phoff > (elf_addr_t) OFF_MAX) { return -ENOEXEC; }

    phdrs = kmalloc(size, M_SLEEPOK);
    if (!phdrs) { return -ENOMEM; }

    n = vfs_pread(fp, phdrs, size, (off_t) hdr->e_phoff);
    if (n < 0 || (size_t) n != size) {
        kfree(phdrs);
        return n < 0 ? n : -ENOEXEC;
    }

    *out = phdrs;
    return 0;
}

static int elf_read_interp(struct file *fp, const elf_phdr *ph, char **out) {
    char   *path;
    ssize_t n;

    if (ph->p_filesz < 2 || ph->p_filesz > PATH_MAX) { return -ENOEXEC; }
    if (ph->p_offset > (elf_addr_t) OFF_MAX) { return -ENOEXEC; }

    path = kmalloc(ph->p_filesz, M_SLEEPOK);
    if (!path) { return -ENOMEM; }

    n = vfs_pread(fp, path, ph->p_filesz, (off_t) ph->p_offset);
    if (n < 0 || (size_t) n != ph->p_filesz || path[ph->p_filesz - 1] != '\0') {
        kfree(path);
        return n < 0 ? n : -ENOEXEC;
    }

    *out = path;
    return 0;
}

static inline int elf_prot(Elf_Word flags) {
    int prot = 0;

    if (flags & PF_R) { prot |= PROT_READ; }
    if (flags & PF_W) { prot |= PROT_WRITE | PROT_READ; }
    if (flags & PF_X) { prot |= PROT_EXEC | PROT_READ; }

    return prot;
}

static inline int elf_check_load_segment(const elf_phdr *ph) {
    if (ph->p_filesz > ph->p_memsz) { return -ENOEXEC; }
    if (ph->p_vaddr >= ARCH_STACK_TOP || ph->p_memsz > ARCH_STACK_TOP - ph->p_vaddr) { return -ENOEXEC; }
    if (ph->p_offset > (elf_addr_t) OFF_MAX - ph->p_filesz) { return -ENOEXEC; }
    if ((ph->p_vaddr - ph->p_offset) & (PAGE_SIZE - 1)) { return -ENOEXEC; }

    return 0;
}

static int elf_map_segment(struct vmspace *vs, struct file *fp, const elf_phdr *ph, virt_addr_t bias) {
    virt_addr_t start      = bias + ph->p_vaddr;
    virt_addr_t map_start  = PG_ALIGN_DN(start);
    virt_addr_t file_end   = start + ph->p_filesz;
    virt_addr_t mem_end    = PG_ALIGN_UP(start + ph->p_memsz);
    virt_addr_t anon_start = map_start;
    int         prot       = elf_prot(ph->p_flags);
    int         res;

    if (ph->p_filesz) {
        anon_start = PG_ALIGN_UP(file_end);
        res        = vms_mmap(vs,
                              map_start,
                              anon_start - map_start,
                              prot,
                              MAP_PRIVATE | MAP_FIXED,
                              fp,
                              (off_t) PG_ALIGN_DN(ph->p_offset),
                              NULL);
        if (res) { return res; }

        if (ph->p_memsz > ph->p_filesz && anon_start != file_end) {
            if (prot & PROT_WRITE) {
                if ((res = clear_vms(vs, (void *) file_end, anon_start - file_end))) { return res; }
            } else {
                pr_debug(exec_log, pr_fmt("can't clear tail of read-only segment at %#lx\n"), file_end);
            }
        }
    }

    if (mem_end > anon_start) {
        res = vms_mmap(vs,
                       anon_start,
                       mem_end - anon_start,
                       prot,
                       MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED,
                       NULL,
                       0,
                       NULL);
        if (res) { return res; }
    }

    return 0;
}

static int elf_map_image(struct vmspace *vs,
                         struct file    *fp,
                         const elfhdr   *hdr,
                         const elf_phdr *phdrs,
                         virt_addr_t     hint,
                         virt_addr_t    *biasp) {
    virt_addr_t lo = ~(virt_addr_t) 0, hi = 0, base, bias;
    int         res;

    for (size_t i = 0; i < hdr->e_phnum; i++) {
        const elf_phdr *ph = &phdrs[i];

        if (ph->p_type != PT_LOAD || ph->p_memsz == 0) { continue; }
        if ((res = elf_check_load_segment(ph))) { return res; }

        lo = MIN(lo, PG_ALIGN_DN(ph->p_vaddr));
        hi = MAX(hi, PG_ALIGN_UP(ph->p_vaddr + ph->p_memsz));
    }
    if (lo >= hi) { return -ENOEXEC; }

    if (hdr->e_type == ET_EXEC) {
        if (lo < ARCH_USER_START) { return -ENOEXEC; }
        res = vms_mmap(vs, lo, hi - lo, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, NULL, 0, &base);
        if (res) { return res == -EEXIST ? -ENOEXEC : res; }
        bias = 0;
    } else {
        res = -EEXIST;
        if (hint) {
            res = vms_mmap(vs,
                           hint,
                           hi - lo,
                           PROT_NONE,
                           MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE,
                           NULL,
                           0,
                           &base);
        }
        if (res == -EEXIST) {
            res = vms_mmap(vs, hint, hi - lo, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, NULL, 0, &base);
        }
        if (res) { return res; }
        bias = base - lo;
    }

    for (size_t i = 0; i < hdr->e_phnum; i++) {
        const elf_phdr *ph = &phdrs[i];

        if (ph->p_type != PT_LOAD || ph->p_memsz == 0) { continue; }
        if ((res = elf_map_segment(vs, fp, ph, bias))) { return res; }
    }

    *biasp = bias;
    return 0;
}

static virt_addr_t elf_phdr_addr(const elfhdr *hdr, const elf_phdr *phdrs, virt_addr_t bias) {
    for (size_t i = 0; i < hdr->e_phnum; i++) {
        if (phdrs[i].p_type == PT_PHDR) { return bias + phdrs[i].p_vaddr; }
    }

    for (size_t i = 0; i < hdr->e_phnum; i++) {
        const elf_phdr *ph = &phdrs[i];

        if (ph->p_type != PT_LOAD) { continue; }
        if (hdr->e_phoff >= ph->p_offset && hdr->e_phoff - ph->p_offset < ph->p_filesz) {
            return bias + ph->p_vaddr + (hdr->e_phoff - ph->p_offset);
        }
    }

    return 0;
}

static int elf_load_interp(struct vmspace *vs, const char *path, virt_addr_t *base, virt_addr_t *entry) {
    struct file *fp;
    elfhdr       hdr;
    elf_phdr    *phdrs;
    ssize_t      n;
    int          res;

    if ((res = exec_open(path, &fp))) { return res; }

    n = vfs_pread(fp, &hdr, sizeof(hdr), 0);
    if (n < 0 || (size_t) n != sizeof(hdr)) {
        res = n < 0 ? n : -ENOEXEC;
        goto out_file;
    }
    if ((res = elf_check_header(&hdr))) { goto out_file; }
    if ((res = elf_read_phdrs(fp, &hdr, &phdrs))) { goto out_file; }

    if ((res = elf_map_image(vs, fp, &hdr, phdrs, 0, base))) { goto out_phdrs; }
    *entry = *base + hdr.e_entry;

out_phdrs:
    kfree(phdrs);
out_file:
    fput(fp);
    return res;
}

// TODO: use rng_get_bytes() once the kernel RNG is implemented, until then AT_RANDOM is NOT random
static inline void elf_random_bytes(u8 *buf, size_t len) {
    memset(buf, 0, len);
}

static inline void auxv_push(word_t *vec, size_t *n, size_t cap, word_t type, word_t val) {
    BUG_ON(*n + 2 > cap);
    vec[(*n)++] = type;
    vec[(*n)++] = val;
}

static inline int stack_push(struct vmspace *vs, virt_addr_t *sp, const void *data, size_t len) {
    *sp -= len;
    return copyout_to_vms(vs, (void *) *sp, data, len);
}

static int elf_create_tables(struct binprm *bp, const struct elf_info *info) {
    struct vmspace *vs   = bp->bp_newvm;
    struct args    *a    = bp->bp_args;
    const char     *strs = a->buf + a->start;
    virt_addr_t     sp   = bp->bp_stackp;
    virt_addr_t     execfn, platform = 0, strings, random;
    u8              rnd[ELF_RANDOM_BYTES];
    const char     *str;
    word_t         *vec;
    size_t          nvec, n = 0;
    int             res;

    if ((res = stack_push(vs, &sp, bp->bp_filename, strlen(bp->bp_filename) + 1))) { return res; }
    execfn = sp;
#ifdef ELF_PLATFORM
    if ((res = stack_push(vs, &sp, ELF_PLATFORM, sizeof(ELF_PLATFORM)))) { return res; }
    platform = sp;
#endif
    if ((res = stack_push(vs, &sp, strs, a->end - a->start))) { return res; }
    strings = sp;

    sp = ALIGN_DOWN(sp, ARCH_STACK_ALIGN);
    elf_random_bytes(rnd, sizeof(rnd));
    if ((res = stack_push(vs, &sp, rnd, sizeof(rnd)))) { return res; }
    random = sp;

    nvec = 1 + (a->argc + 1) + (a->envc + 1) + ELF_AUXV_MAX * 2;
    vec  = kmalloc(nvec * sizeof(word_t), M_SLEEPOK);
    if (!vec) { return -ENOMEM; }

    vec[n++] = a->argc;
    str      = strs;
    for (size_t i = 0; i < a->argc; i++) {
        vec[n++] = strings + (str - strs);
        str += strlen(str) + 1;
    }
    vec[n++] = 0;
    for (size_t i = 0; i < a->envc; i++) {
        vec[n++] = strings + (str - strs);
        str += strlen(str) + 1;
    }
    vec[n++] = 0;

    auxv_push(vec, &n, nvec, AT_PHDR, info->phdr);
    auxv_push(vec, &n, nvec, AT_PHENT, sizeof(elf_phdr));
    auxv_push(vec, &n, nvec, AT_PHNUM, info->phnum);
    auxv_push(vec, &n, nvec, AT_PAGESZ, PAGE_SIZE);
    auxv_push(vec, &n, nvec, AT_BASE, info->base);
    auxv_push(vec, &n, nvec, AT_FLAGS, 0);
    auxv_push(vec, &n, nvec, AT_ENTRY, info->entry);
    // TODO: report real credentials once processes have them
    auxv_push(vec, &n, nvec, AT_UID, 0);
    auxv_push(vec, &n, nvec, AT_EUID, 0);
    auxv_push(vec, &n, nvec, AT_GID, 0);
    auxv_push(vec, &n, nvec, AT_EGID, 0);
    auxv_push(vec, &n, nvec, AT_SECURE, 0);
    auxv_push(vec, &n, nvec, AT_CLKTCK, BASE_TICK_FRQ);
#ifdef ELF_HWCAP
    auxv_push(vec, &n, nvec, AT_HWCAP, ELF_HWCAP);
#endif
#ifdef ELF_PLATFORM
    auxv_push(vec, &n, nvec, AT_PLATFORM, platform);
#endif
    auxv_push(vec, &n, nvec, AT_RANDOM, random);
    auxv_push(vec, &n, nvec, AT_EXECFN, execfn);
    auxv_push(vec, &n, nvec, AT_NULL, 0);

    sp  = ALIGN_DOWN(sp - n * sizeof(word_t), ARCH_STACK_ALIGN);
    res = copyout_to_vms(vs, (void *) sp, vec, n * sizeof(word_t));
    kfree(vec);
    if (res) { return res; }

    bp->bp_stackp = sp;
    return 0;
}

static int binfmt_elf_load(struct binprm *bp) {
    struct process *p          = bp->bp_thrd->t_proc;
    struct elf_info info       = {0};
    int             stack_prot = PROT_READ | PROT_WRITE;
    char           *interp     = NULL;
    elf_phdr       *phdrs;
    elfhdr          hdr;
    virt_addr_t     bias;
    int             res;

    if (bp->bp_hdr_len < sizeof(elfhdr) || memcmp(bp->bp_hdr, ELFMAG, SELFMAG) != 0) { return EXEC_NOTBINFMT; }
    memcpy(&hdr, bp->bp_hdr, sizeof(elfhdr));

    if ((res = elf_check_header(&hdr))) { return res; }
    if ((res = elf_read_phdrs(bp->bp_file, &hdr, &phdrs))) { return res; }

    for (size_t i = 0; i < hdr.e_phnum; i++) {
        const elf_phdr *ph = &phdrs[i];

        if (ph->p_type == PT_INTERP) {
            if (interp) {
                res = -ENOEXEC;
                goto out;
            }
            if ((res = elf_read_interp(bp->bp_file, ph, &interp))) { goto out; }
        } else if (ph->p_type == PT_GNU_STACK && (ph->p_flags & PF_X)) {
            stack_prot |= PROT_EXEC;
        }
    }

    bp->bp_newvm = vmspace_new(p);
    if (!bp->bp_newvm) {
        res = -ENOMEM;
        goto out;
    }

    if ((res = vms_create_stack(bp->bp_newvm, p, stack_prot, &bp->bp_stackp))) { goto out; }
    if ((res = elf_map_image(bp->bp_newvm, bp->bp_file, &hdr, phdrs, ELF_ET_DYN_BASE, &bias))) { goto out; }

    info.phdr    = elf_phdr_addr(&hdr, phdrs, bias);
    info.phnum   = hdr.e_phnum;
    info.entry   = bias + hdr.e_entry;
    bp->bp_entry = info.entry;

    if (interp) {
        pr_debug(exec_log, pr_fmt("%s: loading interpreter %s\n"), bp->bp_path, interp);
        if ((res = elf_load_interp(bp->bp_newvm, interp, &info.base, &bp->bp_entry))) { goto out; }
    }

    if (bp->bp_entry < ARCH_USER_START || bp->bp_entry >= ARCH_STACK_TOP) {
        res = -ENOEXEC;
        goto out;
    }

    if ((res = elf_create_tables(bp, &info))) { goto out; }

    pr_debug(exec_log,
             pr_fmt("%s: entry %#lx, stack %#lx, base %#lx\n"),
             bp->bp_path,
             bp->bp_entry,
             bp->bp_stackp,
             info.base);
    res = EXEC_READY;

out:
    if (interp) { kfree(interp); }
    kfree(phdrs);
    return res;
}

static struct binfmt binfmt_elf = {
        .bf_name = "elf",
        .bf_load = binfmt_elf_load,
};

DEFINE_INITCALL(binfmt_elf_init) {
    register_binfmt(&binfmt_elf);
}
