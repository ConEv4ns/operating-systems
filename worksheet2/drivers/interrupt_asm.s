extern interrupt_handler

section .text

; Every vector gets a small stub that pushes the same layout, then jumps to
; common_interrupt_handler. The CPU only pushes an error code for some
; exceptions, so the others push a dummy 0 to keep the stack uniform.
%macro no_error_code_interrupt_handler 1
global interrupt_handler_%1
interrupt_handler_%1:
    push dword 0
    push dword %1
    jmp common_interrupt_handler
%endmacro

%macro error_code_interrupt_handler 1
global interrupt_handler_%1
interrupt_handler_%1:
    push dword %1
    jmp common_interrupt_handler
%endmacro

common_interrupt_handler:
    pusha
    cld                         ; C code expects the direction flag clear
    push dword [esp + 32]       ; pusha stored 8 registers (32 bytes), so this is the interrupt number
    call interrupt_handler
    add esp, 4
    popa
    add esp, 8                  ; drop the interrupt number and error code
    iretd

no_error_code_interrupt_handler 0
no_error_code_interrupt_handler 1
no_error_code_interrupt_handler 2
no_error_code_interrupt_handler 3
no_error_code_interrupt_handler 4
no_error_code_interrupt_handler 5
no_error_code_interrupt_handler 6
no_error_code_interrupt_handler 7
error_code_interrupt_handler 8
no_error_code_interrupt_handler 9
error_code_interrupt_handler 10
error_code_interrupt_handler 11
error_code_interrupt_handler 12
error_code_interrupt_handler 13
error_code_interrupt_handler 14
no_error_code_interrupt_handler 15
no_error_code_interrupt_handler 16
error_code_interrupt_handler 17
no_error_code_interrupt_handler 18
no_error_code_interrupt_handler 19
no_error_code_interrupt_handler 20
error_code_interrupt_handler 21
no_error_code_interrupt_handler 22
no_error_code_interrupt_handler 23
no_error_code_interrupt_handler 24
no_error_code_interrupt_handler 25
no_error_code_interrupt_handler 26
no_error_code_interrupt_handler 27
no_error_code_interrupt_handler 28
no_error_code_interrupt_handler 29
error_code_interrupt_handler 30
no_error_code_interrupt_handler 31
no_error_code_interrupt_handler 32
no_error_code_interrupt_handler 33
no_error_code_interrupt_handler 34
no_error_code_interrupt_handler 35
no_error_code_interrupt_handler 36
no_error_code_interrupt_handler 37
no_error_code_interrupt_handler 38
no_error_code_interrupt_handler 39
no_error_code_interrupt_handler 40
no_error_code_interrupt_handler 41
no_error_code_interrupt_handler 42
no_error_code_interrupt_handler 43
no_error_code_interrupt_handler 44
no_error_code_interrupt_handler 45
no_error_code_interrupt_handler 46
no_error_code_interrupt_handler 47

section .data

; the C code uses this table to fill in the IDT
global interrupt_stub_table
interrupt_stub_table:
    dd interrupt_handler_0
    dd interrupt_handler_1
    dd interrupt_handler_2
    dd interrupt_handler_3
    dd interrupt_handler_4
    dd interrupt_handler_5
    dd interrupt_handler_6
    dd interrupt_handler_7
    dd interrupt_handler_8
    dd interrupt_handler_9
    dd interrupt_handler_10
    dd interrupt_handler_11
    dd interrupt_handler_12
    dd interrupt_handler_13
    dd interrupt_handler_14
    dd interrupt_handler_15
    dd interrupt_handler_16
    dd interrupt_handler_17
    dd interrupt_handler_18
    dd interrupt_handler_19
    dd interrupt_handler_20
    dd interrupt_handler_21
    dd interrupt_handler_22
    dd interrupt_handler_23
    dd interrupt_handler_24
    dd interrupt_handler_25
    dd interrupt_handler_26
    dd interrupt_handler_27
    dd interrupt_handler_28
    dd interrupt_handler_29
    dd interrupt_handler_30
    dd interrupt_handler_31
    dd interrupt_handler_32
    dd interrupt_handler_33
    dd interrupt_handler_34
    dd interrupt_handler_35
    dd interrupt_handler_36
    dd interrupt_handler_37
    dd interrupt_handler_38
    dd interrupt_handler_39
    dd interrupt_handler_40
    dd interrupt_handler_41
    dd interrupt_handler_42
    dd interrupt_handler_43
    dd interrupt_handler_44
    dd interrupt_handler_45
    dd interrupt_handler_46
    dd interrupt_handler_47