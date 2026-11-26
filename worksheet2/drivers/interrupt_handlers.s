global load_idt

section .text

; stack: [esp + 4] address of the IDT descriptor
load_idt:
    mov eax, [esp + 4]
    lidt [eax]
    ret