.text

.macro PUSH_GPRS
    pushq %rax
    pushq %rbx
    pushq %rcx
    pushq %rdx
    pushq %rsi
    pushq %rdi
    pushq %rbp
    pushq %r8
    pushq %r9
    pushq %r10
    pushq %r11
    pushq %r12
    pushq %r13
    pushq %r14
    pushq %r15
.endm

.macro POP_GPRS
    popq %r15
    popq %r14
    popq %r13
    popq %r12
    popq %r11
    popq %r10
    popq %r9
    popq %r8
    popq %rbp
    popq %rdi
    popq %rsi
    popq %rdx
    popq %rcx
    popq %rbx
    popq %rax
.endm

.extern schedule_from_irq

.global irq0_stub
.type irq0_stub, @function

irq0_stub:
    cld
    PUSH_GPRS

    movq %rsp, %rdi
    andq $-16, %rsp

    call schedule_from_irq

    movq %rax, %rsp
    POP_GPRS
    iretq

.size irq0_stub, .-irq0_stub
.section .note.GNU-stack,"",@progbits