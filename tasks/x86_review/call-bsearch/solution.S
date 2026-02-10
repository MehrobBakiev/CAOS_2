        .intel_syntax noprefix
        .text
        .global bsearch40
        .global wrap
wrap:
bsearch40:
        push    rbp
        mov     rbp, rsp
        push    rbx
        push    r12
        sub     rsp, 16

        mov     rbx, rdi
        mov     r12, rsi
        mov     dword ptr [rsp], 40

        lea     rdi, [rsp]
        mov     rsi, rbx
        mov     rdx, r12
        mov     ecx, 4
        lea     r8,  [rip + c]
        call    bsearch

        test    rax, rax
        je      .nf
        sub     rax, rbx
        shr     rax, 2
        jmp     .e
.nf:
        mov     eax, -1
.e:
        add     rsp, 16
        pop     r12
        pop     rbx
        leave
        ret

c:
        mov     eax, dword ptr [rdi]
        mov     edx, dword ptr [rsi]

        mov     ecx, eax
        and     ecx, 1
        mov     r8d, edx
        and     r8d, 1

        cmp     ecx, r8d
        je      .p
        mov     eax, r8d
        sub     eax, ecx
        ret

.p:
        test    ecx, ecx
        jne     .od

        cmp     eax, edx
        je      .z
        jl      .evl
        mov     eax, 1
        ret
.evl:
        mov     eax, -1
        ret

.od:
        cmp     eax, edx
        je      .z
        jg      .odg
        mov     eax, 1
        ret
.odg:
        mov     eax, -1
        ret

.z:
        xor     eax, eax
        ret
