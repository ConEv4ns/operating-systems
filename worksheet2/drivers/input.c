#include "input.h"
#include "console.h"

#define INPUT_BUFFER_SIZE 256

/*
 * Circular buffer. head is only written by the interrupt handler and tail
 * only by getc, so the two sides never write the same variable.
 * One slot is left empty so that full and empty can be told apart.
 */
static volatile char buffer[INPUT_BUFFER_SIZE];
static volatile u32int head;
static volatile u32int tail;

/* called from the keyboard interrupt; drops the character if the buffer is full */
void input_push(char c)
{
    u32int next = (head + 1) % INPUT_BUFFER_SIZE;

    if (next == tail) {
        return;
    }
    buffer[head] = c;
    head = next;
}

/* blocks until a character is available */
char getc(void)
{
    char c;

    for (;;) {
        asm volatile("cli");
        if (head != tail) {
            break;
        }
        /* sti only takes effect after the next instruction, so no interrupt slips in before hlt */
        asm volatile("sti; hlt");
    }

    c = buffer[tail];
    tail = (tail + 1) % INPUT_BUFFER_SIZE;
    asm volatile("sti");
    return c;
}

/* reads up to size - 1 characters, echoing them; returns the line length */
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
            /* only erase characters typed in this line, never the prompt */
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