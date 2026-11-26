global loader
extern kmain

MAGIC_NUMBER      equ 0x1BADB002    ; GRUB looks for this to recognise a kernel
FLAGS             equ 0x0
CHECKSUM          equ -MAGIC_NUMBER ; magic + flags + checksum must add up to 0
KERNEL_STACK_SIZE equ 4096

section .bss
align 4
kernel_stack:
    resb KERNEL_STACK_SIZE

section .text
align 4

dd MAGIC_NUMBER
dd FLAGS
dd CHECKSUM

loader:
    mov esp, kernel_stack + KERNEL_STACK_SIZE   ; the stack grows down, so start at the top
    call kmain

.loop:
    jmp .loop