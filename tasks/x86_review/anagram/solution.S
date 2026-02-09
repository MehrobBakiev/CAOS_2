        .intel_syntax noprefix
        .text
        .global main
main:
        push    rbp
        mov     rbp, rsp
        push    rbx
        sub     rsp, 1032
        mov     rbx, rsp

        lea     rdi, [rbx]
        xor     eax, eax
        mov     ecx, 256
        rep stosd

.r1:
        call    getchar
        cmp     eax, 10
        je      .r2
        cmp     eax, 32
        je      .r1
        cmp     eax, 'A'
        jb      .r1a
        cmp     eax, 'Z'
        ja      .r1a
        add     eax, 32
.r1a:
        mov     edx, eax
        and     edx, 255
        lea     rsi, [rbx + rdx*4]
        add     dword ptr [rsi], 1
        jmp     .r1

.r2:
.r3:
        call    getchar
        cmp     eax, 10
        je      .r4
        cmp     eax, 32
        je      .r3
        cmp     eax, 'A'
        jb      .r3a
        cmp     eax, 'Z'
        ja      .r3a
        add     eax, 32
.r3a:
        mov     edx, eax
        and     edx, 255
        lea     rsi, [rbx + rdx*4]
        sub     dword ptr [rsi], 1
        jmp     .r3

.r4:
        xor     edx, edx
.v:
        cmp     edx, 256
        je      .ok
        mov     eax, dword ptr [rbx + rdx*4]
        test    eax, eax
        jne     .no
        inc     edx
        jmp     .v

.ok:
        lea     rdi, [rip + y0]
        call    puts
        xor     eax, eax
        jmp     .x

.no:
        lea     rdi, [rip + n0]
        call    puts
        xor     eax, eax

.x:
        add     rsp, 1032
        pop     rbx
        leave
        ret

        .section .rodata
y0:
        .asciz  "YES"
n0:
        .asciz  "NO"
