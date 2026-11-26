%include "asm_io.inc"

segment .data

ask_name  db "Enter your name: ",0
ask_num   db "Enter a number greater than 50 and less than 100: ",0
hello     db "Welcome, ",0
bang      db "!",0
error_msg db "Error: number must be greater than 50 and less than 100",0

segment .bss

username resb 32
count    resd 1

segment .text
global asm_main

asm_main:

    enter 0,0
    pusha

    mov eax, ask_name
    call print_string

    mov ebx, 0

read_name:

    call read_char
    cmp eax, 10             ; newline ends the name
    je name_done
    cmp eax, -1             ; EOF
    je name_done
    cmp ebx, 31             ; buffer full: keep reading but discard
    jge read_name
    mov [username + ebx], al
    inc ebx
    jmp read_name

name_done:

    mov byte [username + ebx], 0    ; null-terminate for print_string

    mov eax, ask_num
    call print_string

    call read_int
    mov [count], eax

    cmp eax, 50
    jle invalid

    cmp eax, 100
    jge invalid

    mov ecx, [count]

print_loop:

    mov eax, hello
    call print_string
    mov eax, username
    call print_string
    mov eax, bang
    call print_string
    call print_nl

    loop print_loop         ; decrements ecx, repeats while non-zero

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