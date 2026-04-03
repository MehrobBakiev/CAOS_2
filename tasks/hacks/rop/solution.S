    .intel_syntax noprefix
    .global rop
rop:
    lea rax, [rip + z]
    push rax
    lea rax, [rip + y]
    push rax
    lea rax, [rip + f1 + 7]
    push rax
    lea rax, [rip + str1]
    ret

y:
    lea rax, [rip + z]
    push rax
    lea rax, [rip + f1 + 7]
    push rax
    lea rax, [rip + str2]

z:
    ret