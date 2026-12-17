; ZERO x86-64 Windows assembly test.
bits 64
default rel

extern zero_open
extern zero_update
extern zero_close

global main

section .data
title_rgb:     db "asm_png_rgb.png", 0
title_rgba:    db "asm_png_rgba.png", 0
title_indexed: db "asm_png_indexed.png", 0
title_guard:   db "asm_png_guard.png", 0

fb_rgb: db 255,0,0, 0,255,0, 0,0,255, 10,20,30
fb_rgba: db 100,0,0,255, 0,100,0,128, 0,0,100,64, 10,20,30,200
idx_a: db 0,1,2,3
idx_b: db 3,2,1,0

section .bss
pal: resb 768

section .text
main:
    sub rsp, 40

    ; RGB scaled 2x
    lea rcx, [title_rgb]
    mov edx, 2
    mov r8d, 2
    mov r9d, 3
    mov dword [rsp+32], 2
    call zero_open
    lea rcx, [fb_rgb]
    xor edx, edx
    call zero_update
    cmp eax, 1
    jne .fail
    call zero_close

    ; RGBA
    lea rcx, [title_rgba]
    mov edx, 2
    mov r8d, 2
    mov r9d, 4
    mov dword [rsp+32], 1
    call zero_open
    lea rcx, [fb_rgba]
    xor edx, edx
    call zero_update
    cmp eax, 1
    jne .fail
    call zero_close

    ; Indexed palette guard, then palette and reuse
    lea rdi, [pal]
    mov eax, 0
.zero_pal:
    cmp eax, 768
    jge .pal_done
    mov byte [rdi+rax], 0
    inc eax
    jmp .zero_pal
.pal_done:
    mov byte [pal + 0], 255
    mov byte [pal + 4], 255
    mov byte [pal + 8], 255
    mov byte [pal + 9], 10
    mov byte [pal + 10], 20
    mov byte [pal + 11], 30

    lea rcx, [title_indexed]
    mov edx, 2
    mov r8d, 2
    mov r9d, 1
    mov dword [rsp+32], 1
    call zero_open
    lea rcx, [idx_a]
    xor edx, edx
    call zero_update
    test eax, eax
    jne .fail
    lea rcx, [idx_a]
    lea rdx, [pal]
    call zero_update
    cmp eax, 1
    jne .fail
    lea rcx, [idx_b]
    xor edx, edx
    call zero_update
    cmp eax, 1
    jne .fail
    call zero_close

    ; New open resets palette: indexed update without palette must fail
    lea rcx, [title_guard]
    mov edx, 2
    mov r8d, 2
    mov r9d, 1
    mov dword [rsp+32], 1
    call zero_open
    lea rcx, [idx_a]
    xor edx, edx
    call zero_update
    test eax, eax
    jne .fail
    call zero_close

    xor eax, eax
    add rsp, 40
    ret
.fail:
    mov eax, 1
    add rsp, 40
    ret
