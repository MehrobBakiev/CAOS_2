    .intel_syntax noprefix
    .global rop
rop:
    push 0
    lea rax, [rip + str2]
    push rax
    lea rax, [rip + f1 + 9]
    push rax
    push 0
    lea rax, [rip + str1]
    push rax
    lea rax, [rip + f1 + 9]
    push rax
    ret

    .section .note.GNU-stack,"",@progbits