        .intel_syntax noprefix
        .text
        .global wrap
        .global tarshtein

wrap:
tarshtein:
        xor r8, r8

h:
        cmp byte ptr [rdi], 0
        je e

        mov al, byte ptr [rdi + 156]
        cmp al, 0
        je c
        cmp al, '0'
        jne s

c:
        mov rsi, rdi
        mov rdx, rdi

n:
        mov al, byte ptr [rsi]
        cmp al, 0
        je q
        cmp al, '/'
        jne m
        lea rdx, [rsi + 1]

m:
        inc rsi
        jmp n

q:
        cmp dword ptr [rdx], 0x736f6163
        jne s
        cmp dword ptr [rdx + 4], 0x6c6d652e
        jne s
        cmp byte ptr [rdx + 8], 0
        jne s
        inc r8

s:
        xor r9, r9
        lea rsi, [rdi + 124]
        mov ecx, 12

p:
        movzx eax, byte ptr [rsi]
        inc rsi
        sub eax, '0'
        cmp eax, 7
        ja x
        lea r9, [rax + r9 * 8]

x:
        dec ecx
        jne p

        lea r9, [r9 + 511]
        shr r9, 9
        inc r9
        shl r9, 9
        add rdi, r9
        jmp h

e:
        mov rax, r8
        ret