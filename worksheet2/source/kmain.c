#include "../drivers/console.h"
#include "../drivers/interrupts.h"
#include "../drivers/terminal.h"

void kmain(void)
{
    console_clear();
    console_puts("ConnorOS\n");
    console_puts("Type 'help' for a list of commands.\n\n");

    interrupts_install_idt();
    asm volatile("sti");

    terminal_run();
}