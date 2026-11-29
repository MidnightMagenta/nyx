#include <asi/irq.h>
#include <asi/msr.h>
#include <sys/tls.h>

void arch_reset_tls() {
    flags_t flags = arch_irq_save();
    wrmsr(MSR_KERNEL_GS_BASE, 0);
    wrmsr(MSR_FS_BASE, 0);
    arch_irq_restore(flags);
}
