        .intel_syntax noprefix
        .global process
process:
        sub     rsp, 16
        lea     rdi, [rip + .L.str]
        mov     rsi, rsp
        xor     eax, eax
        call    __isoc99_scanf@PLT
        mov     rax, qword ptr [rsp]
        test    rax, rax
        je      .LBB0_1
        js      .LBB0_3
        add     rax, rax
        mov     rsp, rbp
        pop     rbp
        ret
.LBB0_1:
        mov     eax, 42
        mov     rsp, rbp
        pop     rbp
        ret
.LBB0_3:
        add     rax, 7
        mov     rsp, rbp
        pop     rbp
        ret

.L.str:
        .asciz  "%lld"
