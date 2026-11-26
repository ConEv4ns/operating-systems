#ifndef INCLUDE_INTERRUPTS
#define INCLUDE_INTERRUPTS

#include "types.h"

struct IDT
{
    u16int size;
    u32int address;
} __attribute__((packed));

struct IDTDescriptor
{
    u16int offset_low;
    u16int segment_selector;
    u8int reserved;
    u8int type_and_attr;
    u16int offset_high;
} __attribute__((packed));

extern u32int interrupt_stub_table[];

void interrupt_handler(u32int interrupt);
void interrupts_install_idt(void);
void load_idt(u32int idt_address);

#endif