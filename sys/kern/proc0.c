#include <sys/align.h>
#include <sys/atomic.h>
#include <sys/filedesc.h>
#include <sys/list.h>
#include <sys/mem_units.h>
#include <sys/mm/mm_types.h>
#include <sys/proc.h>
#include <sys/refcount.h>
#include <sys/stddef.h>
#include <sys/string.h>

#include <asi/bug.h>
#include <asi/memory.h>
#include <asi/page.h>

extern char init_stack_top[];

struct vmspace __proc0_vmspace;
struct thread  proc0;
struct process proc0_proc;

static inline void proc0_vmspace_init() {
    __proc0_vmspace.v_pgd = NULL;
    refcount_init(&__proc0_vmspace.v_refcount, 1);
    list_init(&__proc0_vmspace.v_vmmap);
    __proc0_vmspace.v_mmap_base = ALIGN_DOWN(ARCH_USER_END - proc0_proc.p_rlimits[RLIMIT_STACK].rlim_cur, PAGE_SIZE);
}

static inline void proc0_thread_init() {
    atomic_store_explicit(&proc0.t_flags, 0, ATOMIC_RELAXED);
    proc0.t_state  = TS_RUNNING;
    proc0.t_kstack = init_stack_top;
    proc0.t_tid    = 0;
    proc0.t_proc   = &proc0_proc;
    proc0.t_wchan  = NULL;

    list_init(&proc0.t_qnode);
    list_init(&proc0.t_thrd_node);
    list_init(&proc0.t_gthrd_node);
    list_add_tail(&proc0.t_gthrd_node, &thread_list);
}

static inline void proc0_process_init() {
    atomic_store_explicit(&proc0_proc.p_flags, 0, ATOMIC_RELAXED);
    proc0_proc.p_state = PS_NORMAL;
    proc0_proc.p_mm    = &__proc0_vmspace;
    proc0_proc.p_pid   = 0;
    refcount_init(&proc0_proc.p_live_thrd_cnt, 1);
    proc0_proc.p_parent  = NULL;
    proc0_proc.p_xstatus = 0;
    memcpy(&proc0_proc.p_rlimits, &rlim_init_limits, sizeof(rlim_init_limits));

    BUG_ON(fdinit(&proc0_proc));

    list_init(&proc0_proc.p_thrds_list);
    list_init(&proc0_proc.p_children);
    list_init(&proc0_proc.p_siblings);
    list_init(&proc0_proc.p_gproc_node);
    list_add_tail(&proc0.t_thrd_node, &proc0_proc.p_thrds_list);
    list_add_tail(&proc0_proc.p_gproc_node, &proc_list);
}

void proc0_init() {
    proc0_thread_init();
    proc0_process_init();
    proc0_vmspace_init();
}
