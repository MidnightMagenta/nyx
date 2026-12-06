.globl _start
.extern main
.text

_start:
    xorl    %ebp, %ebp
    movq    (%rsp), %rdi
    leaq    8(%rsp), %rsi
    leaq    8(%rsi,%rdi,8), %rdx
    andq    $-16, %rsp
    call    main
    movq    $7, %rax
    movl    %eax, %edi
    syscall
.hang:
    ud2
