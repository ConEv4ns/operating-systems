%include "asm_io.inc"

segment .data

msg1      db "Enter start (1-100): ",0
msg2      db "Enter end (1-100): ",0
msg3      db "Sum of range: ",0
error_msg db "Error: need 1 <= start <= end <= 100",0

segment .bss

array  resd 100
start  resd 1
finish resd 1

segment .text
global asm_main

asm_main:

    enter 0,0
    pusha

    mov ecx, 0

fill_array:

    mov eax, ecx
    add eax, 1
    mov [array + ecx*4], eax    ; element i holds i+1

    inc ecx

    cmp ecx, 100
    jl fill_array

    mov eax, msg1
    call print_string
    call read_int
    mov [start], eax

    mov eax, msg2
    call print_string
    call read_int
    mov [finish], eax

    mov eax, [start]
    cmp eax, 1
    jl invalid

    cmp eax, [finish]
    jg invalid

    mov eax, [finish]
    cmp eax, 100
    jg invalid

    mov ecx, [start]
    dec ecx                     ; convert 1-based position to array index
    mov edx, [finish]
    dec edx
    mov ebx, 0

sum_loop:

    add ebx, [array + ecx*4]

    inc ecx

    cmp ecx, edx
    jle sum_loop

    mov eax, msg3
    call print_string
    mov eax, ebx
    call print_int
    call print_nl

    jmp done

invalid:

    mov eax, error_msg
    call print_string
    call print_nl

done:

    popa
    mov eax, 0
    leave
    ret