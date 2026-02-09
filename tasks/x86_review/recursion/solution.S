        .intel_syntax noprefix
        .text
        .global ackermann
ackermann:
        push    rbp
        mov     rbp, rsp
        push    rbx
        push    r12

        mov     rbx, rdi
        mov     r12, rsi

        test    rbx, rbx
        jne     .m
        lea     rax, [r12 + 1]
        jmp     .e

.m:
        test    r12, r12
        jne     .b
        lea     rdi, [rbx - 1]
        mov     esi, 1
        call    ackermann
        jmp     .e

.b:
        mov     rdi, rbx
        lea     rsi, [r12 - 1]
        call    ackermann
        lea     rdi, [rbx - 1]
        mov     rsi, rax
        call    ackermann

.e:
        pop     r12
        pop     rbx
        leave
        ret