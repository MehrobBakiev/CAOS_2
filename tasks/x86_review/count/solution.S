        .intel_syntax noprefix
        .global count
count:
        xor     eax, eax
.l:
        mov     dl, byte ptr [rdi]
        test    dl, dl
        je      .e

        cmp     dl, '0'
        jb      .n
        cmp     dl, '9'
        jbe     .k

        cmp     dl, 'A'
        jb      .c
        cmp     dl, 'Z'
        jbe     .k

.c:
        cmp     dl, 'a'
        jb      .n
        cmp     dl, 'z'
        jbe     .k

.n:
        inc     rax
.k:
        inc     rdi
        jmp     .l
.e:
        ret
