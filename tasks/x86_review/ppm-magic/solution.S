.intel_syntax noprefix
.global ppm_magick

ppm_magick:
  push rbx
  push r12
  push r13
  push r14
  push r15

  mov rsi, rdi

  cmp byte ptr [rsi], 'P'
  jne x
  cmp byte ptr [rsi+1], '6'
  jne x
  add rsi, 2

  call a
  call b
  mov ebx, eax

  call a
  call b
  mov r12d, eax

  call a
  call b
  mov r13d, eax

  call a
  mov r14, rsi

  mov eax, ebx
  imul rax, r12
  lea r15, [rax + rax*2]

  cmp r13d, 255
  jg w2

  mov rcx, r15
  mov rdi, r14

  mov rdx, rcx
  shr rcx, 3
  jz r1
lq:
  mov rax, qword ptr [rdi]
  not rax
  mov qword ptr [rdi], rax
  add rdi, 8
  dec rcx
  jnz lq

r1:
  and rdx, 7
  jz o
lb:
  mov al, byte ptr [rdi]
  not al
  mov byte ptr [rdi], al
  inc rdi
  dec rdx
  jnz lb
  jmp o

w2:
  mov rcx, r15
  mov rdi, r14
  mov r9d, r13d
l2:
  movzx eax, byte ptr [rdi]
  shl eax, 8
  movzx edx, byte ptr [rdi+1]
  or eax, edx
  mov edx, r9d
  sub edx, eax
  mov eax, edx
  mov byte ptr [rdi], ah
  mov byte ptr [rdi+1], al
  add rdi, 2
  dec rcx
  jnz l2

o:
x:
  pop r15
  pop r14
  pop r13
  pop r12
  pop rbx
  ret

a:
a0:
  mov al, byte ptr [rsi]
  cmp al, 0
  je a9
  cmp al, '#'
  je a2
  cmp al, ' '
  je a1
  cmp al, 9
  je a1
  cmp al, 10
  je a1
  cmp al, 13
  je a1
  cmp al, 12
  je a1
  ret
a1:
  inc rsi
  jmp a0
a2:
  inc rsi
a3:
  mov al, byte ptr [rsi]
  cmp al, 0
  je a9
  inc rsi
  cmp al, 10
  jne a3
  jmp a0
a9:
  ret

b:
  xor eax, eax
b0:
  mov dl, byte ptr [rsi]
  cmp dl, '0'
  jb b9
  cmp dl, '9'
  ja b9
  imul eax, eax, 10
  movzx edx, dl
  sub edx, '0'
  add eax, edx
  inc rsi
  jmp b0
b9:
  ret
