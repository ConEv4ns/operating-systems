global outb
global inb

section .text

; cdecl: arguments are on the stack, [esp] holds the return address
outb:
    mov al, [esp + 8]       ; data
    mov dx, [esp + 4]       ; port
    out dx, al
    ret

inb:
    mov dx, [esp + 4]       ; port
    in al, dx               ; result is returned in al
    ret