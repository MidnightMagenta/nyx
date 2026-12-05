#include <sys/exec.h>
#include <sys/proc.h>
#include <sys/string.h>
#include <sys/tls.h>

#include <asi/cpuid.h>
#include <asi/elf.h>
#include <asi/exec.h>
#include <asi/gdt.h>

#define RFLAGS_IF       (1 << 9)
#define RFLAGS_RESERVED (1 << 1)

unsigned long arch_elf_hwcap() {
    u32 eax, ebx, ecx, edx;

    cpuid(1, 0, &eax, &ebx, &ecx, &edx);
    return edx;
}

void arch_exec_commit(struct binprm *bp) {
    struct trap_frame *tf = thread_trap_frame(bp->bp_thrd);

    memset(&tf->regs, 0, sizeof(tf->regs));
    tf->vector       = 0;
    tf->ecode        = 0;
    tf->frame.rip    = bp->bp_entry;
    tf->frame.rsp    = bp->bp_stackp;
    tf->frame.cs     = USER_CODE64_SEGMENT;
    tf->frame.ss     = USER_DATA_SEGMENT;
    tf->frame.rflags = RFLAGS_IF | RFLAGS_RESERVED;

    arch_reset_tls();
}
