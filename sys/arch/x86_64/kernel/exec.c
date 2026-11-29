#include <sys/exec.h>
#include <sys/proc.h>
#include <sys/tls.h>

#include <asi/gdt.h>

void arch_exec_commit(struct exec_ctx *ctx, struct thread *t) {
    struct trap_frame *tf = (struct trap_frame *) ((char *) t->t_kstack + PAGE_SIZE) - 1;

    tf->frame.rip    = ctx->ex_entry;
    tf->frame.rsp    = ctx->ex_stack;
    tf->frame.cs     = USER_CODE64_SEGMENT;
    tf->frame.ss     = USER_DATA_SEGMENT;
    tf->frame.rflags = 0x202;

    arch_reset_tls();
}
