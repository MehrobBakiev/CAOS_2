.intel_syntax noprefix
.global product

.section .rodata
.align 16
sm:
  .float 1.0, -1.0, 1.0, -1.0

.text
product:
  test edi, edi
  jne .L0
  xorps xmm0, xmm0
  movss DWORD PTR [rcx], xmm0
  ret

.L0:
  xorps xmm0, xmm0
  movaps xmm7, XMMWORD PTR [rip + sm]

  mov eax, edi
  mov r8d, edi
  and r8d, 3
  shr eax, 2

  test eax, eax
  je .L2

.L1:
  movups xmm1, XMMWORD PTR [rsi]
  movups xmm2, XMMWORD PTR [rdx]
  mulps xmm1, xmm2
  mulps xmm1, xmm7
  addps xmm0, xmm1
  add rsi, 16
  add rdx, 16
  dec eax
  jne .L1

.L2:
  test r8d, r8d
  je .L4

  movss xmm3, xmm7
  movaps xmm5, xmm7
  shufps xmm5, xmm5, 0x55

.L3:
  movss xmm1, DWORD PTR [rsi]
  movss xmm2, DWORD PTR [rdx]
  mulss xmm1, xmm2
  mulss xmm1, xmm3
  addss xmm0, xmm1
  mulss xmm3, xmm5
  add rsi, 4
  add rdx, 4
  dec r8d
  jne .L3

.L4:
  haddps xmm0, xmm0
  haddps xmm0, xmm0
  movss DWORD PTR [rcx], xmm0
  ret