#include "interrupts.h"
#include "pic.h"
#include "io.h"
#include "console.h"
#include "input.h"
#include "keyboard.h"

#define IDT_COUNT 256
#define STUB_COUNT 48
#define INTERRUPTS_KEYBOARD 33

static struct IDTDescriptor idt_descriptors[IDT_COUNT];
static struct IDT idt;
static char exception_msg[] = "\nCPU EXCEPTION 00\n";

static void interrupts_init_descriptor(u32int index, u32int address, u16int selector)
{
    idt_descriptors[index].offset_low = address & 0xFFFF;
    idt_descriptors[index].segment_selector = selector;
    idt_descriptors[index].reserved = 0;
    idt_descriptors[index].type_and_attr = 0x8E;    /* present, ring 0, 32-bit interrupt gate */
    idt_descriptors[index].offset_high = (address >> 16) & 0xFFFF;
}

void interrupts_install_idt(void)
{
    u16int cs;
    u32int i;

    /* use the code segment GRUB set up instead of assuming 0x08 */
    asm volatile("mov %%cs, %0" : "=r"(cs));

    for (i = 0; i < STUB_COUNT; i++) {
        interrupts_init_descriptor(i, interrupt_stub_table[i], cs);
    }

    idt.address = (u32int)&idt_descriptors;
    idt.size = sizeof(idt_descriptors) - 1;
    load_idt((u32int)&idt);

    pic_remap(PIC_1_OFFSET, PIC_2_OFFSET);

    /* discard stale bytes, a full output buffer stops further keyboard interrupts */
    while (inb(0x64) & 1) {
        inb(0x60);
    }
}

void interrupt_handler(u32int interrupt)
{
    /* CPU exceptions: show the number and stop instead of rebooting */
    if (interrupt < 32) {
        exception_msg[15] = '0' + (interrupt / 10);
        exception_msg[16] = '0' + (interrupt % 10);
        console_puts(exception_msg);
        for (;;) {
            asm volatile("cli; hlt");
        }
    }

    if (interrupt == INTERRUPTS_KEYBOARD) {
        /* status port bit 0 says a byte is waiting */
        while (inb(0x64) & 1) {
            u8int scan_code = keyboard_read_scan_code();
            u8int ascii = keyboard_scan_code_to_ascii(scan_code);
            if (ascii != 0) {
                input_push((char)ascii);
            }
        }
    }

    pic_acknowledge(interrupt);
}