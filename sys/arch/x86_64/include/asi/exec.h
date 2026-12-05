#ifndef _ASI_EXEC_H
#define _ASI_EXEC_H

#include <asi/memory.h>
#include <asi/page.h>

#define ARCH_STACK_TOP   PG_ALIGN_DN(ARCH_USER_END)
#define ARCH_STACK_ALIGN 16

struct binprm;

void arch_exec_commit(struct binprm *bp);

#endif
