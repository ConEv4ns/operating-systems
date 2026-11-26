#ifndef INCLUDE_CONSOLE_H
#define INCLUDE_CONSOLE_H

#include "types.h"

void console_clear(void);
void console_putc(char c);
void console_puts(const char *s);

#endif