#include "console.h"
#include "io.h"

#define WIDTH 80
#define HEIGHT 25
#define COLOUR 0x0A
#define CELL(c) ((u16int)((COLOUR << 8) | (u8int)(c)))

static volatile u16int *const video = (volatile u16int *)0xB8000;
static u16int cx;
static u16int cy;

static void update_cursor(void)
{
    u16int pos = cy * WIDTH + cx;

    outb(0x3D4, 14);
    outb(0x3D5, (pos >> 8) & 0xFF);
    outb(0x3D4, 15);
    outb(0x3D5, pos & 0xFF);
}

static void scroll(void)
{
    u32int i;

    for (i = 0; i < WIDTH * (HEIGHT - 1); i++) {
        video[i] = video[i + WIDTH];
    }
    for (i = WIDTH * (HEIGHT - 1); i < WIDTH * HEIGHT; i++) {
        video[i] = CELL(' ');
    }
    cy = HEIGHT - 1;
}

void console_clear(void)
{
    u32int i;

    for (i = 0; i < WIDTH * HEIGHT; i++) {
        video[i] = CELL(' ');
    }
    cx = 0;
    cy = 0;
    update_cursor();
}

void console_putc(char c)
{
    if (c == '\n') {
        cx = 0;
        cy++;
    } else if (c == '\b') {
        if (cx > 0) {
            cx--;
            video[cy * WIDTH + cx] = CELL(' ');
        } else if (cy > 0) {
            cy--;
            cx = WIDTH - 1;
            video[cy * WIDTH + cx] = CELL(' ');
        }
    } else {
        video[cy * WIDTH + cx] = CELL(c);
        cx++;
        if (cx >= WIDTH) {
            cx = 0;
            cy++;
        }
    }

    if (cy >= HEIGHT) {
        scroll();
    }
    update_cursor();
}

void console_puts(const char *s)
{
    while (*s) {
        console_putc(*s);
        s++;
    }
}