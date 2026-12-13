#include <asi/asm_linkage.h>
#include <prekernel/multiboot2.h>
#include <prekernel/proto.h>

#define MB2_HEADER_LENGTH (mb2_header_end - mb2_header)

.section .boot_header, "a"

.align 8
mb2_header:
    .long   MB2_HEADER_MAGIC
    .long   MB2_ARCH_i386
    .long   MB2_HEADER_LENGTH
    .long   -(MB2_HEADER_MAGIC + MB2_ARCH_i386 + MB2_HEADER_LENGTH)

    // the image is position independent, let the bootloader place it anywhere
.align 8
    .short  MB2_HEADER_TAG_RELOCATABLE
    .short  MB2_HEADER_TAG_OPTIONAL
    .long   24
    .long   0x00100000                  // min_addr
    .long   0xFFFFFFFF                  // max_addr
    .long   0x1000                      // align
    .long   MB2_LOAD_PREFERENCE_LOWEST

.align 8
    .short  MB2_HEADER_TAG_END
    .short  0
    .long   8
mb2_header_end:

.section .head.text, "ax"
.code32

/*
 * EAX = multiboot2 bootloader magic
 * EBX = physical address of the multiboot2 boot information
 */
ENTRY(prekernel_entry)
    cli
    cmpl    $MB2_BOOTLOADER_MAGIC, %eax
    jne     .Lbad_boot

    // there is no stack yet, borrow the reserved field of the boot
    // information header to find out where the image was loaded
    leal    8(%ebx), %esp
    call    .Lbase
.Lbase:
    popl    %ebp

    leal    (mb2_stack_top - .Lbase)(%ebp), %esp
    movl    %ebx, %esi
    jmp     EXT_C(prekernel_startup_32)

.Lbad_boot:
    hlt
    jmp     .Lbad_boot

.section .early_bss, "aw", @nobits
.align 0x1000
mb2_stack:
    .skip   PREKERNEL_STACK_SIZE
mb2_stack_top:
