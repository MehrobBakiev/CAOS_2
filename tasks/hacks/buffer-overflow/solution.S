        .global fill_buffer
        .extern strcpy

        .section .rodata
s:
        .asciz "Прошу соблюдать правила ВШЭ"

        .text
fill_buffer:
        leaq    -64(%rdi), %rdi
        leaq    s(%rip), %rsi
        jmp     strcpy@PLT