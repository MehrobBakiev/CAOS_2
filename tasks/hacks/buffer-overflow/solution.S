        .global fill_buffer
        .extern strcpy

        .section .rodata
x:
        .asciz "Прошу соблюдать правила ВШЭ"

        .text
fill_buffer:
        leaq    64(%rdi), %rdi
        leaq    x(%rip), %rsi
        jmp     strcpy@PLT

        .section .note.GNU-stack,"",@progbits