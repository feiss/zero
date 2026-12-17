; Basic ZERO x86-64 Windows assembly PNG example.
; Build in a folder containing zero.asm and main.asm:
;   nasm -f win64 zero.asm
;   nasm -f win64 main.asm
;   gcc main.obj zero.obj -o main.exe
;   .\main.exe

bits 64
default rel

extern zero_open
extern zero_update
extern zero_close

global main

section .data
title: db "gradient.png", 0

section .bss
fb: resb 320 * 200 * 3

section .text
main:
    sub rsp, 40

    xor r8d, r8d                 ; y
.y_loop:
    cmp r8d, 200
    jge .done
    xor r9d, r9d                 ; x
.x_loop:
    cmp r9d, 320
    jge .y_done

    mov eax, r9d
    imul eax, 255
    xor edx, edx
    mov ecx, 319
    div ecx
    mov r11d, eax

    mov eax, r8d
    imul eax, 255
    xor edx, edx
    mov ecx, 199
    div ecx

    mov r10d, r8d
    imul r10d, 320
    add r10d, r9d
    imul r10d, 3
    lea rdx, [fb]
    add rdx, r10
    mov [rdx], r11b
    mov [rdx+1], al
    mov byte [rdx+2], 64

    inc r9d
    jmp .x_loop
.y_done:
    inc r8d
    jmp .y_loop

.done:
    lea rcx, [title]
    mov edx, 320
    mov r8d, 200
    mov r9d, 3
    mov dword [rsp+32], 1
    call zero_open

    lea rcx, [fb]
    xor edx, edx
    call zero_update

    call zero_close
    xor eax, eax
    add rsp, 40
    ret
