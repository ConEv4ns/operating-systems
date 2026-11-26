#include "keyboard.h"
#include "io.h"

#define KEYBOARD_DATA_PORT 0x60

/* scan code set 1, indexed by the key-press code; 0 means no printable character */
static const char scan_code_map[KEYBOARD_MAX_ASCII + 1] = {
    0, 0, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b', 0,
    'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n', 0, 'a', 's',
    'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`', 0, '\\', 'z', 'x', 'c', 'v',
    'b', 'n', 'm', ',', '.', '/', 0, '*', 0, ' ', 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, '7', '8', '9', '-', '4', '5', '6', '+', '1',
    '2', '3', '0', '.'
};

u8int keyboard_read_scan_code(void)
{
    return inb(KEYBOARD_DATA_PORT);
}

u8int keyboard_scan_code_to_ascii(u8int scan_code)
{
    /* bit 7 set means the key was released */
    if ((scan_code & 0x80) || scan_code > KEYBOARD_MAX_ASCII) {
        return 0;
    }
    return scan_code_map[scan_code];
}