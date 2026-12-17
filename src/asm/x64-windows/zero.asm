; ZERO x86-64 Windows assembly PNG backend.
; Assemble with NASM: nasm -f win64 zero.asm
; Link with MinGW GCC: gcc main.obj zero.obj -o main.exe

bits 64
default rel

extern malloc
extern free
extern CreateFileA
extern WriteFile
extern CloseHandle

global zero_open
global zero_update
global zero_close

section .data
filename_ptr: dq 0
tag_ihdr: db "IHDR"
tag_idat: db "IDAT"
tag_iend: db "IEND"

section .bss
z_width: resd 1
z_height: resd 1
z_depth: resd 1
z_scale: resd 1
z_has_palette: resd 1
z_palette: resb 768

section .text

; zero_open(title, w, h, d, s)
zero_open:
    mov [rel filename_ptr], rcx
    mov eax, 1
    cmp edx, 0
    jle .w_ok
    mov eax, edx
.w_ok:
    mov [rel z_width], eax
    mov eax, 1
    cmp r8d, 0
    jle .h_ok
    mov eax, r8d
.h_ok:
    mov [rel z_height], eax
    mov eax, 4
    cmp r9d, 1
    je .d1
    cmp r9d, 3
    jne .d_done
    mov eax, 3
    jmp .d_done
.d1:
    mov eax, 1
.d_done:
    mov [rel z_depth], eax
    mov eax, [rsp+40]
    cmp eax, 0
    jg .s_ok
    mov eax, 1
.s_ok:
    mov [rel z_scale], eax
    mov dword [rel z_has_palette], 0
    ret

zero_close:
    mov dword [rel z_has_palette], 0
    ret

; crc_update(ecx = crc, rdx = data, r8d = len) -> eax
crc_update:
    mov eax, ecx
    test r8d, r8d
    jle .done
    xor r9d, r9d
.byte_loop:
    movzx r10d, byte [rdx+r9]
    xor eax, r10d
    mov r11d, 8
.bit_loop:
    mov r10d, eax
    and r10d, 1
    shr eax, 1
    test r10d, r10d
    jz .no_xor
    xor eax, 0xEDB88320
.no_xor:
    dec r11d
    jnz .bit_loop
    inc r9
    cmp r9d, r8d
    jb .byte_loop
.done:
    ret

; adler32(rcx = data, edx = len) -> eax
adler32:
    push rbx
    mov ebx, edx
    mov r8d, 1
    xor r9d, r9d
    xor r10d, r10d
    test ebx, ebx
    jle .done
.loop:
    movzx eax, byte [rcx+r10]
    add r8d, eax
    mov eax, r8d
    xor edx, edx
    mov r11d, 65521
    div r11d
    mov r8d, edx
    add r9d, r8d
    mov eax, r9d
    xor edx, edx
    div r11d
    mov r9d, edx
    inc r10
    cmp r10d, ebx
    jb .loop
.done:
    mov eax, r9d
    shl eax, 16
    or eax, r8d
    pop rbx
    ret

; append_chunk(rcx = dst, rdx = tag, r8 = data, r9d = len) -> rax = new dst
append_chunk:
    push rbx
    push rsi
    push rdi
    sub rsp, 64
    mov rdi, rcx
    mov rbx, rdx
    mov rsi, r8
    mov [rsp+40], r9
    mov [rsp+48], r8
    mov eax, r9d
    bswap eax
    mov [rdi], eax
    add rdi, 4
    mov eax, [rbx]
    mov [rdi], eax
    add rdi, 4
    mov rcx, [rsp+40]
    rep movsb
    mov [rsp+56], rdi
    mov rdx, rbx
    mov r8d, 4
    mov ecx, 0xFFFFFFFF
    call crc_update
    mov ecx, eax
    mov rdx, [rsp+48]
    mov r8d, dword [rsp+40]
    call crc_update
    xor eax, 0xFFFFFFFF
    bswap eax
    mov rdi, [rsp+56]
    mov [rdi], eax
    add rdi, 4
    mov rax, rdi
    add rsp, 64
    pop rdi
    pop rsi
    pop rbx
    ret

%define OFF_OUT_W        32
%define OFF_OUT_H        36
%define OFF_CHANNELS     40
%define OFF_STRIDE       44
%define OFF_PIXELS_SIZE  48
%define OFF_RAW_SIZE     56
%define OFF_IDAT_SIZE    64
%define OFF_PNG_SIZE     72
%define OFF_WRITTEN      80
%define OFF_SUCCESS      84
%define OFF_RAW_PTR      88
%define OFF_IDAT_PTR     96
%define OFF_PNG_PTR      104
%define OFF_IHDR         112

; zero_update(void *fb, void *pal)
zero_update:
    push rbp
    push rbx
    push rsi
    push rdi
    push r12
    push r13
    push r14
    push r15
    sub rsp, 136

    mov r12, rcx
    test rdx, rdx
    jz .pal_done
    lea rdi, [z_palette]
    mov rsi, rdx
    mov ecx, 768
    rep movsb
    mov dword [z_has_palette], 1
.pal_done:
    cmp dword [z_depth], 1
    jne .depth_ok
    cmp dword [z_has_palette], 0
    jne .depth_ok
    xor eax, eax
    jmp .return
.depth_ok:
    xor r13d, r13d
    mov qword [rsp+OFF_RAW_PTR], 0
    mov qword [rsp+OFF_IDAT_PTR], 0
    mov qword [rsp+OFF_PNG_PTR], 0

    mov eax, [z_width]
    imul eax, [z_scale]
    mov [rsp+OFF_OUT_W], eax
    mov eax, [z_height]
    imul eax, [z_scale]
    mov [rsp+OFF_OUT_H], eax

    mov eax, 4
    cmp dword [z_depth], 3
    jne .ch_ok
    mov eax, 3
.ch_ok:
    mov [rsp+OFF_CHANNELS], eax
    mov ebx, [rsp+OFF_OUT_W]
    imul ebx, eax
    mov [rsp+OFF_STRIDE], ebx

    mov ecx, ebx
    mov eax, [rsp+OFF_OUT_H]
    imul rax, rcx
    mov [rsp+OFF_PIXELS_SIZE], rax

    lea ecx, [ebx+1]
    mov eax, [rsp+OFF_OUT_H]
    imul rax, rcx
    mov [rsp+OFF_RAW_SIZE], rax

    mov rcx, [rsp+OFF_PIXELS_SIZE]
    call malloc
    test rax, rax
    jz .cleanup_fail
    mov r13, rax

    mov rcx, [rsp+OFF_RAW_SIZE]
    call malloc
    test rax, rax
    jz .cleanup_fail
    mov [rsp+OFF_RAW_PTR], rax

    ; Convert framebuffer to tightly packed pixels.
    xor r14d, r14d
.y_loop:
    cmp r14d, [rsp+OFF_OUT_H]
    jge .fill_done
    mov eax, r14d
    xor edx, edx
    div dword [z_scale]
    mov ebx, eax
    xor r15d, r15d
.x_loop:
    cmp r15d, [rsp+OFF_OUT_W]
    jge .x_done
    mov eax, r15d
    xor edx, edx
    div dword [z_scale]
    mov edx, ebx
    imul edx, dword [z_width]
    add edx, eax

    mov eax, r14d
    imul eax, [rsp+OFF_OUT_W]
    add eax, r15d
    mov edi, eax
    mov ecx, dword [rsp+OFF_CHANNELS]
    imul rdi, rcx
    add rdi, r13

    cmp dword [z_depth], 1
    je .put_indexed
    cmp dword [z_depth], 3
    je .put_rgb
.put_rgba:
    movsxd rdx, edx
    shl rdx, 2
    lea rsi, [r12+rdx]
    mov eax, [rsi]
    mov [rdi], eax
    jmp .pixel_done
.put_rgb:
    movsxd rdx, edx
    lea rdx, [rdx+rdx*2]
    lea rsi, [r12+rdx]
    mov al, [rsi]
    mov [rdi], al
    mov al, [rsi+1]
    mov [rdi+1], al
    mov al, [rsi+2]
    mov [rdi+2], al
    jmp .pixel_done
.put_indexed:
    movsxd rdx, edx
    movzx eax, byte [r12+rdx]
    imul ecx, eax, 3
    lea rsi, [z_palette]
    add rsi, rcx
    mov al, [rsi]
    mov [rdi], al
    mov al, [rsi+1]
    mov [rdi+1], al
    mov al, [rsi+2]
    mov [rdi+2], al
    mov byte [rdi+3], 255
.pixel_done:
    inc r15d
    jmp .x_loop
.x_done:
    inc r14d
    jmp .y_loop
.fill_done:

    ; Build PNG scanlines (filter byte 0 per row).
    xor r14d, r14d
.raw_y_loop:
    cmp r14d, [rsp+OFF_OUT_H]
    jge .raw_done
    mov eax, [rsp+OFF_STRIDE]
    inc eax
    mov ecx, r14d
    imul rcx, rax
    mov rdi, [rsp+OFF_RAW_PTR]
    add rdi, rcx
    mov byte [rdi], 0
    inc rdi
    mov eax, [rsp+OFF_STRIDE]
    mov ecx, r14d
    imul rcx, rax
    lea rsi, [r13+rcx]
    mov ecx, dword [rsp+OFF_STRIDE]
    rep movsb
    inc r14d
    jmp .raw_y_loop
.raw_done:

    ; idat_size = 2 + blocks*5 + raw_size + 4
    mov rax, [rsp+OFF_RAW_SIZE]
    add rax, 65534
    xor rdx, rdx
    mov rcx, 65535
    div rcx
    imul rax, 5
    add rax, [rsp+OFF_RAW_SIZE]
    add rax, 6
    mov [rsp+OFF_IDAT_SIZE], rax
    mov rcx, rax
    call malloc
    test rax, rax
    jz .cleanup_fail
    mov [rsp+OFF_IDAT_PTR], rax

    mov rbx, rax
    mov byte [rbx], 0x78
    mov byte [rbx+1], 0x01
    add rbx, 2
    xor r14, r14
.idat_loop:
    mov r15, [rsp+OFF_RAW_SIZE]
    sub r15, r14
    cmp r15, 65535
    jbe .len_ok
    mov r15, 65535
.len_ok:
    mov rax, r14
    add rax, r15
    cmp rax, [rsp+OFF_RAW_SIZE]
    mov eax, 0
    sete al
    mov [rbx], al
    inc rbx
    mov eax, r15d
    mov [rbx], al
    mov [rbx+1], ah
    add rbx, 2
    mov eax, r15d
    not eax
    mov [rbx], al
    mov [rbx+1], ah
    add rbx, 2
    mov rdx, [rsp+OFF_RAW_PTR]
    add rdx, r14
    mov rsi, rdx
    mov rdi, rbx
    mov rcx, r15
    rep movsb
    mov rbx, rdi
    add r14, r15
    cmp r14, [rsp+OFF_RAW_SIZE]
    jb .idat_loop

    mov rcx, [rsp+OFF_RAW_PTR]
    mov edx, dword [rsp+OFF_RAW_SIZE]
    call adler32
    bswap eax
    mov [rbx], eax
    add rbx, 4

    ; Build the PNG file.
    mov rax, [rsp+OFF_IDAT_SIZE]
    add rax, 57
    mov [rsp+OFF_PNG_SIZE], rax
    mov rcx, rax
    call malloc
    test rax, rax
    jz .cleanup_fail
    mov [rsp+OFF_PNG_PTR], rax

    mov rbx, rax
    mov rax, 0x0A1A0A0D474E5089
    mov [rbx], rax
    add rbx, 8

    mov eax, [rsp+OFF_OUT_W]
    bswap eax
    mov [rsp+OFF_IHDR], eax
    mov eax, [rsp+OFF_OUT_H]
    bswap eax
    mov [rsp+OFF_IHDR+4], eax
    mov byte [rsp+OFF_IHDR+8], 8
    mov al, 6
    cmp dword [rsp+OFF_CHANNELS], 3
    jne .color_ok
    mov al, 2
.color_ok:
    mov [rsp+OFF_IHDR+9], al
    mov byte [rsp+OFF_IHDR+10], 0
    mov byte [rsp+OFF_IHDR+11], 0
    mov byte [rsp+OFF_IHDR+12], 0

    mov rcx, rbx
    lea rdx, [tag_ihdr]
    lea r8, [rsp+OFF_IHDR]
    mov r9d, 13
    call append_chunk
    mov rbx, rax

    mov rcx, rbx
    lea rdx, [tag_idat]
    mov r8, [rsp+OFF_IDAT_PTR]
    mov r9, [rsp+OFF_IDAT_SIZE]
    call append_chunk
    mov rbx, rax

    mov rcx, rbx
    lea rdx, [tag_iend]
    xor r8d, r8d
    xor r9d, r9d
    call append_chunk

    mov rcx, [filename_ptr]
    mov edx, 0x40000000
    xor r8d, r8d
    xor r9d, r9d
    mov dword [rsp+32], 2
    mov dword [rsp+40], 0x80
    mov qword [rsp+48], 0
    call CreateFileA
    cmp rax, -1
    je .cleanup_fail
    mov r15, rax

    mov rcx, r15
    mov rdx, [rsp+OFF_PNG_PTR]
    mov r8, [rsp+OFF_PNG_SIZE]
    lea r9, [rsp+OFF_WRITTEN]
    mov qword [rsp+32], 0
    call WriteFile
    mov dword [rsp+OFF_SUCCESS], eax
    mov rcx, r15
    call CloseHandle
    mov r15d, [rsp+OFF_SUCCESS]
    test r15d, r15d
    setne r15b
    movzx r15d, r15b
    jmp .cleanup

.cleanup_fail:
    xor r15d, r15d
.cleanup:
    mov rcx, [rsp+OFF_PNG_PTR]
    test rcx, rcx
    jz .skip_png
    call free
.skip_png:
    mov rcx, [rsp+OFF_IDAT_PTR]
    test rcx, rcx
    jz .skip_idat
    call free
.skip_idat:
    mov rcx, [rsp+OFF_RAW_PTR]
    test rcx, rcx
    jz .skip_raw
    call free
.skip_raw:
    test r13, r13
    jz .skip_pixels
    mov rcx, r13
    call free
.skip_pixels:
    mov eax, r15d

.return:
    add rsp, 136
    pop r15
    pop r14
    pop r13
    pop r12
    pop rdi
    pop rsi
    pop rbx
    pop rbp
    ret
