#ifndef INCLUDE_INPUT_H
#define INCLUDE_INPUT_H

#include "types.h"

void input_push(char c);
char getc(void);
u32int readline(char *buffer, u32int size);

#endif