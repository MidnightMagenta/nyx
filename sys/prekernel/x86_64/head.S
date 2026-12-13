#include <asi/asm_linkage.h>

#define PREKERNEL_CS 0x08
#define PREKERNEL_DS 0x10

#define X86_CR0_PE  0x00000001
#define X86_CR0_PG  0x80000000
#define X86_CR4_PAE 0x00000020

#define MSR_EFER 0xC0000080
#define EFER_LME 0x00000100

#define CPUID_EXT_MAX      0x80000000
#define CPUID_EXT_FEATURES 0x80000001
#define CPUID_EXT_LM_BIT   29

#define PTE_TABLE 0x003 /* present, writable */
#define PDE_LARGE 0x083 /* present, writable, 2 MiB page */

/* identity mapping the low 4 GiB takes a PML4, a PDPT and 4 PDs */
#define EARLY_NR_PD         4
#define EARLY_PGTABLES_SIZE ((2 + EARLY_NR_PD) * 0x1000)

.section .head.text, "ax"
.code32

/*
 * Common 32 bit entry point, jumped to by the protocol entry code.
 *
 * Expects:
 *  - 32 bit protected mode, paging disabled, interrupts disabled
 *  - flat 4 GiB code and data segments
 *  - ESP at the top of a stack at least PREKERNEL_STACK_SIZE bytes in size
 *  - ESI holding the protocol argument, which is passed on to prekernel_main()
 *  - the whole image located below 4 GiB
 *
 * The image is position independent, so everything here is addressed relative
 * to the runtime address of .Lbase.
 */
ENTRY(prekernel_startup_32)
    cli
    cld
    andl    $~0xF, %esp

    call    .Lbase
.Lbase:
    popl    %ebp

    // verify the CPU supports long mode
    movl    $CPUID_EXT_MAX, %eax
    cpuid
    cmpl    $CPUID_EXT_FEATURES, %eax
    jb      .Lno_long_mode
    movl    $CPUID_EXT_FEATURES, %eax
    cpuid
    btl     $CPUID_EXT_LM_BIT, %edx
    jnc     .Lno_long_mode

    // identity map the low 4 GiB using 2 MiB pages
    leal    (early_pgtables - .Lbase)(%ebp), %ebx
    movl    %ebx, %edi
    xorl    %eax, %eax
    movl    $(EARLY_PGTABLES_SIZE >> 2), %ecx
    rep stosl

    // PML4[0] -> PDPT
    leal    (0x1000 + PTE_TABLE)(%ebx), %eax
    movl    %eax, (%ebx)

    // PDPT[0..EARLY_NR_PD) -> PDs
    leal    0x1000(%ebx), %edi
    leal    (0x2000 + PTE_TABLE)(%ebx), %eax
    movl    $EARLY_NR_PD, %ecx
1:  movl    %eax, (%edi)
    addl    $0x1000, %eax
    addl    $8, %edi
    loop    1b

    leal    0x2000(%ebx), %edi
    movl    $PDE_LARGE, %eax
    movl    $(EARLY_NR_PD * 512), %ecx
1:  movl    %eax, (%edi)
    addl    $0x200000, %eax
    addl    $8, %edi
    loop    1b

    // the GDT descriptor needs the runtime address, build it on the stack
    leal    (prekernel_gdt - .Lbase)(%ebp), %eax
    pushl   %eax
    pushw   $(prekernel_gdt_end - prekernel_gdt - 1)
    lgdt    (%esp)
    addl    $6, %esp

    movl    %cr4, %eax
    orl     $X86_CR4_PAE, %eax
    movl    %eax, %cr4

    movl    %ebx, %cr3

    movl    $MSR_EFER, %ecx
    rdmsr
    orl     $EFER_LME, %eax
    wrmsr

    movl    %cr0, %eax
    orl     $(X86_CR0_PG | X86_CR0_PE), %eax
    movl    %eax, %cr0

    // far return into the 64 bit code segment
    leal    (.Lstartup_32_long - .Lbase)(%ebp), %eax
    pushl   $PREKERNEL_CS
    pushl   %eax
    lret

.Lno_long_mode:
    hlt
    jmp     .Lno_long_mode

.code64
.Lstartup_32_long:
    // the upper halves of the GPRs are undefined after the mode switch
    movl    %esp, %esp
    movl    %esi, %edi
    // fall through

/*
 * Common 64 bit entry point, jumped to by protocol entry code running in long
 * mode, and by prekernel_startup_32.
 *
 * Expects:
 *  - 64 bit long mode, 4 level paging, interrupts disabled
 *  - memory below PREKERNEL_ARCH_ALLOC_LIMIT identity mapped, which includes
 *    the image
 *  - RSP at the top of a stack at least PREKERNEL_STACK_SIZE bytes in size
 *  - RDI holding the protocol argument, which is passed on to prekernel_main()
 *
 * No particular GDT or segment state is required, the prekernel GDT is loaded
 * here.
 */
ENTRY(prekernel_startup_64)
    cli
    cld
    andq    $~0xF, %rsp
    movq    %rdi, %r12

    // the GDT descriptor needs the runtime address, build it on the stack
    leaq    prekernel_gdt(%rip), %rax
    subq    $16, %rsp
    movw    $(prekernel_gdt_end - prekernel_gdt - 1), (%rsp)
    movq    %rax, 2(%rsp)
    lgdt    (%rsp)
    addq    $16, %rsp

    movl    $PREKERNEL_DS, %eax
    movl    %eax, %ds
    movl    %eax, %es
    movl    %eax, %fs
    movl    %eax, %gs
    movl    %eax, %ss

    // reload CS
    leaq    1f(%rip), %rax
    pushq   $PREKERNEL_CS
    pushq   %rax
    lretq

    // the loader is not trusted to have cleared .bss, the stack and the early
    // page tables live in .early_bss, so they are not affected
1:  leaq    __bss_start(%rip), %rdi
    leaq    __bss_end(%rip), %rcx
    subq    %rdi, %rcx
    xorl    %eax, %eax
    rep stosb

    call    EXT_C(prekernel_relocate_self)

    movq    %r12, %rdi
    call    EXT_C(prekernel_main)
    jmp     EXT_C(prekernel_arch_halt)

.section .text, "ax"

/*
 * RDI = page tables
 * RSI = kernel entry
 * RDX = boot_params
 */
ENTRY(prekernel_arch_enter_kernel)
    cli
    movq    %rdi, %cr3
    movq    %rdx, %rdi
    jmpq    *%rsi

ENTRY(prekernel_arch_halt)
    cli
1:  hlt
    jmp     1b

.section .rodata, "a"
.align 16
prekernel_gdt:
    .quad   0x0000000000000000
    .quad   0x00af9b000000ffff  // 64 bit code
    .quad   0x00cf93000000ffff  // flat data
prekernel_gdt_end:

.section .early_bss, "aw", @nobits
.align 0x1000
early_pgtables:
    .skip   EARLY_PGTABLES_SIZE
