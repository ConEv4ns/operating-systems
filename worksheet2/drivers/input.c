#include "input.h"
#include "console.h"

#define INPUT_BUFFER_SIZE 256

/* head is only written by the interrupt handler, tail only by getc, so no lock is needed */
static volatile char buffer[INPUT_BUFFER_SIZE];
static volatile u32int head;
static volatile u32int tail;

void input_push(char c)
{
    u32int next = (head + 1) % INPUT_BUFFER_SIZE;

    if (next == tail) {
        return;
    }
    buffer[head] = c;
    head = next;
}

char getc(void)
{
    char c;

    for (;;) {
        asm volatile("cli");
        if (head != tail) {
            break;
        }
        /* sti takes effect after the next instruction, so no wakeup is lost before hlt */
        asm volatile("sti; hlt");
    }

    c = buffer[tail];
    tail = (tail + 1) % INPUT_BUFFER_SIZE;
    asm volatile("sti");
    return c;
}

u32int readline(char *buf, u32int size)
{
    u32int len = 0;
    char c;

    if (size == 0) {
        return 0;
    }

    for (;;) {
        c = getc();

        if (c == '\n') {
            console_putc('\n');
            break;
        }

        if (c == '\b') {
            if (len > 0) {
                len--;
                console_putc('\b');
            }
        } else if (len < size - 1) {
            buf[len] = c;
            len++;
            console_putc(c);
        }
    }

    buf[len] = 0;
    return len;
}