    .intel_syntax noprefix
    .text
    .global measure_min_time
    .extern check_password

measure_min_time:
    push rbx
    push r12
    push r13
    push r14
    push r15

    mov r12, rdi
    mov r13d, esi
    mov r14, -1
    xor r15d, r15d

    test r13d, r13d
    jle .end

.loop:
    mfence
    rdtsc
    shl rdx, 32
    or rax, rdx
    mov rbx, rax

    mov rdi, r12
    call check_password

    mfence
    rdtsc
    shl rdx, 32
    or rax, rdx
    sub rax, rbx

    cmp rax, r14
    cmovb r14, rax

    inc r15d
    cmp r15d, r13d
    jl .loop

.end:
    mov rax, r14

    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret