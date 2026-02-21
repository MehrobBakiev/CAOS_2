        .intel_syntax noprefix
        .global okay
okay:
        push rbp
        mov rbp, rsp

        movapd xmm2, xmm0
        mulsd xmm2, xmm2
        mulsd xmm2, xmm2

        movapd xmm3, xmm1
        mulsd xmm3, xmm3
        mulsd xmm3, xmm3

        addsd xmm2, xmm3
        sqrtsd xmm2, xmm2

        movsd QWORD PTR [rdi], xmm2

        pop rbp
        ret