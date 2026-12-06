#include <sys/errno.h>
#include <sys/kernel.h>
#include <sys/minmax.h>
#include <sys/mm/address.h>
#include <sys/mm/physmem.h>
#include <sys/mm/virtmem.h>
#include <sys/mman.h>
#include <sys/page_fault.h>
#include <sys/panic.h>
#include <sys/proc.h>
#include <sys/stat.h>
#include <sys/stddef.h>
#include <sys/string.h>
#include <sys/types.h>
#include <sys/vfs.h>

#include <asi/page.h>

DEFINE_SUBSYS_LOG(pgflt_log, "pgflt", CONFIG_PGFLT_LOG_LEVEL);

extern struct vm_map_entry *find_vma(struct vmspace *vs, virt_addr_t va);

static inline unsigned long get_vm_flags(struct vm_map_entry *vma) {
    unsigned long flags = 0;
    if (vma->vm_prot & PROT_EXEC) { flags |= VM_EXEC; }
    if (vma->vm_prot & PROT_READ) { flags |= VM_READ; }
    if (vma->vm_prot & PROT_WRITE) { flags |= VM_WRITE; }
    return flags;
}

static pgflt_result_t handle_cow_page_fault(struct vmspace         *vms,
                                            struct pgflt_info      *pfi,
                                            struct vm_map_entry    *vme,
                                            const struct vm_pginfo *pginfo) {
    virt_addr_t    va    = PG_ALIGN_DN(pfi->pf_addr);
    unsigned long  flags = get_vm_flags(vme) | VM_USER;
    vm_sizeclass_t sc;
    struct page   *old, *new;
    int            res;

    pr_debug(pgflt_log, "    handling COW page fault\n");

    old = phys_to_page(pginfo->pi_phys_base);
    if (refcount_get(&old->pg_refcnt) == 1) {
        res = vm_set_page_prot(vms->v_pgd, va, flags, &sc);
        if (res == -ENOENT) { return PGFLT_RETRY; }
        pr_debug(pgflt_log,
                 "    page %#lx has only one ref - changing prot without allocating new page\n",
                 page_to_phys(old));
        return res ? PGFLT_SIGSEGV : PGFLT_NORMAL;
    }

    new = vm_alloc_page(M_SLEEPOK);
    if (!new) { return PGFLT_OOM; }

    memcpy(page_address(new), page_address(old), PAGE_SIZE);

    res = vm_remap_page(vms->v_pgd, page_to_phys(new), va, flags);
    if (res) {
        vm_put_page(new);
        if (res == -ENOENT) {
            return PGFLT_RETRY;
        } else if (res == -ENOMEM) {
            return PGFLT_OOM;
        }
        return PGFLT_SIGSEGV;
    }

    vm_put_page(old);

    pr_debug(pgflt_log, "    mapped new page %#lx from old %#lx\n", page_to_phys(new), page_to_phys(old));
    return PGFLT_NORMAL;
}

static pgflt_result_t handle_anon_page_fault(struct vmspace *vms, struct pgflt_info *pfi, struct vm_map_entry *vma) {
    virt_addr_t  va = PG_ALIGN_DN(pfi->pf_addr);
    struct page *pg;
    int          res;

    pr_debug(pgflt_log, "    handling anonymous page fault\n");

    pg = vm_alloc_page(M_SLEEPOK);
    if (!pg) { return PGFLT_OOM; }

    if ((res = vm_map_page(vms->v_pgd,
                           page_to_phys(pg),
                           va,
                           get_vm_flags(vma) | VM_USER,
                           vm_sc_for_bytes(PAGE_SIZE),
                           M_SLEEPOK))) {
        vm_put_page(pg);
        if (res == -ENOMEM) { return PGFLT_OOM; }
        return PGFLT_SIGSEGV;
    }

    pr_debug(pgflt_log, "    mapped new page %#lx to va %#lx with prot %#lx\n", page_to_phys(pg), va, vma->vm_prot);

    return PGFLT_NORMAL;
}

static pgflt_result_t handle_file_backed_page_fault(struct vmspace      *vms,
                                                    struct pgflt_info   *pfi,
                                                    struct vm_map_entry *vma) {
    struct inode *inode = f_inode(vma->vm_file);
    off_t         file_off, size;
    size_t        rem, to_read;
    virt_addr_t   va = PG_ALIGN_DN(pfi->pf_addr);
    struct page  *pg;
    void         *frame;
    ssize_t       n;
    int           res;

    pr_debug(pgflt_log, "    handling file backed page fault\n");

    if (!S_ISREG(inode->i_mode)) { return PGFLT_SIGSEGV; }

    size     = inode->i_size;
    file_off = vma->vm_foff + PG_ALIGN_DN(pfi->pf_addr - vma->vm_start);
    rem      = (file_off < size) ? (size_t) (size - file_off) : 0;
    to_read  = MIN(rem, PAGE_SIZE);

    pg = vm_alloc_page(M_SLEEPOK);
    if (!pg) { return PGFLT_OOM; }

    frame = page_address(pg);
    if (to_read > 0) {
        n = vfs_pread(vma->vm_file, frame, to_read, file_off);
        if (n < 0) {
            vm_put_page(pg);
            return PGFLT_SIGBUS;
        }
        to_read = (size_t) n;
    }

    if (to_read < PAGE_SIZE) { memset((char *) frame + to_read, 0, PAGE_SIZE - to_read); }

    if ((res = vm_map_page(vms->v_pgd,
                           page_to_phys(pg),
                           va,
                           get_vm_flags(vma) | VM_USER,
                           vm_sc_for_bytes(PAGE_SIZE),
                           M_SLEEPOK))) {
        vm_put_page(pg);
        if (res == -ENOMEM) { return PGFLT_OOM; }
        return PGFLT_SIGSEGV;
    }

    pr_debug(pgflt_log, "    mapped new page %#lx to va %#lx with prot %#lx\n", page_to_phys(pg), va, vma->vm_prot);

    return PGFLT_NORMAL;
}

pgflt_result_t __handle_user_page_fault(struct vmspace *vs, struct pgflt_info *pfi) {
    struct vm_map_entry *vma;
    struct vm_pginfo     pginfo;
    int                  res;

    if (pfi->pf_reason == PGFLT_RESERVED_BIT) {
        panic("Attempted to access page with reserved bit set at address %#p", pfi->pf_addr);
    }

    vma = find_vma(vs, pfi->pf_addr);
    if (!vma) {
        return PGFLT_SIGSEGV;
    } else if (pfi->pf_write && !(vma->vm_prot & PROT_WRITE)) {
        return PGFLT_SIGSEGV;
    } else if (pfi->pf_exec && !(vma->vm_prot & PROT_EXEC)) {
        return PGFLT_SIGSEGV;
    } else if (!(vma->vm_prot & PROT_READ)) {
        return PGFLT_SIGSEGV;
    }

    res = vm_query_page(vs->v_pgd, PG_ALIGN_DN(pfi->pf_addr), &pginfo);

    if (pfi->pf_reason == PGFLT_NOT_PRESENT && res == -ENOENT) {
        if (vma->vm_flags & MAP_ANONYMOUS) {
            return handle_anon_page_fault(vs, pfi, vma);
        } else if (vma->vm_file) {
            return handle_file_backed_page_fault(vs, pfi, vma);
        }
    } else if (!res && pfi->pf_reason == PGFLT_PROT_VIOLATION) {
        if (!(pginfo.pi_prot & VM_WRITE) && vma->vm_prot & PROT_WRITE) {
            return handle_cow_page_fault(vs, pfi, vma, &pginfo);
        }
    } else {
        return PGFLT_SIGSEGV;
    }

    return PGFLT_SIGSEGV;
}

pgflt_result_t handle_page_fault(struct thread *t, struct pgflt_info *pfi) {
    struct process *p = t->t_proc;
    int             res;

    if (vm_is_addr_user(pfi->pf_addr)) {
        res = __handle_user_page_fault(p->p_mm, pfi);
        if (res == PGFLT_NORMAL) { return PGFLT_NORMAL; }

        if (!pfi->pf_user) {
            return PGFLT_TRY_FIXUP;
        } else {
            return res;
        }
    }

    if (pfi->pf_user) {
        return PGFLT_SIGSEGV; // SIGSEGV
    }

    // handle kernel space fault
    return PGFLT_KERNEL_BUG;
}
