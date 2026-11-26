# Worksheet 2 - Tiny OS (ConnorOS)

**Collaboration and AI use:** I worked individually. AI (Claude) was used in an assisted role, helping me debug problems, check my work and tidy the code comments and this README.

## Building and running

```
make clean && make run
```

`make` compiles the C and assembly, links `kernel.elf`, copies it into `iso/boot`, builds `os.iso` with `genisoimage`, and boots it in QEMU in curses mode. Curses mode cannot receive Ctrl-C, so QEMU also exposes a monitor on port 45454. To quit, open a second terminal:

```
telnet localhost 45454
quit
```

## Layout

| Path | Purpose |
|---|---|
| `source/loader.asm` | Boot entry point, sets up the stack, calls `kmain` |
| `source/kmain.c` | Kernel entry in C |
| `source/link.ld` | Linker script, kernel loaded at 1 MB |
| `drivers/frame_buffer.c` | Part 1 framebuffer driver |
| `drivers/console.c` | Part 2 console with scrolling and hardware cursor |
| `drivers/io.s` | `inb` and `outb` port access |
| `drivers/interrupts.c`, `interrupt_asm.s`, `interrupt_handlers.s` | IDT, interrupt stubs and the C handler |
| `drivers/pic.c` | Interrupt controller remap, mask and acknowledge |
| `drivers/keyboard.c` | Scan code to ASCII |
| `drivers/input.c` | Circular input buffer, `getc` and `readline` |
| `drivers/terminal.c` | The `myos>` shell |

---

# Part 1

## Task 1 - Booting
GRUB loads any ELF kernel whose first 8 KB contains a multiboot header. The header is three 32-bit values: a magic number, flags, and a checksum chosen so the three add up to zero.

```nasm
MAGIC_NUMBER equ 0x1BADB002
FLAGS        equ 0x0
CHECKSUM     equ -MAGIC_NUMBER
```

The first kernel does nothing except write `0xCAFEBABE` into `eax`. Running QEMU with `-d cpu -D logQ.txt` logs the CPU registers, and the log shows `EAX=cafebabe`, which proves the machine booted from scratch into my code.

![QEMU log showing EAX=cafebabe](image.png)

The Makefile copies `kernel.elf` into the GRUB directory structure and `genisoimage` builds a bootable ISO using the `stage2_eltorito` boot image. `make run` boots that ISO in QEMU. GRUB's boot screen confirms it found the multiboot kernel and its entry point.

![GRUB loading kernel.elf](image-1.png)

## Task 2 - Calling C from assembly
C needs a stack, and at boot there isn't one, so the loader reserves 4 KB and points `esp` at its top (stacks grow downwards) before calling `kmain`.

```nasm
loader:
    mov esp, kernel_stack + KERNEL_STACK_SIZE
    call kmain
```

C functions follow the cdecl convention: arguments are pushed right to left and the result comes back in `eax`. I implemented `sum_of_three` plus two functions of my own.

```c
int sum_of_three(int a, int b, int c)
{
    return a + b + c;
}

int multiply(int a, int b)
{
    return a * b;
}

int subtract(int a, int b)
{
    return a - b;
}
```

The kernel calls each function and prints the result on the framebuffer.

![sum_of_three, multiply and subtract output](image-5.png)

## Task 3 - Framebuffer
The framebuffer is memory-mapped I/O. Writing to `0xB8000` changes what is on screen. Every cell is two bytes: the character, then a colour attribute. An 80x25 screen is 80 * 25 * 2 bytes, and the cell at column x, row y starts at `(y * 80 + x) * 2`.

```c
void fb_write_char(char c)
{
    fb[fb_index++] = c;
    fb[fb_index++] = fb_colour;
}

void fb_move(unsigned short x, unsigned short y)
{
    fb_index = (y * 80 + x) * 2;
}
```

The API is `fb_write_char`, `fb_write_string`, `fb_write_int`, `fb_move`, `fb_set_colour` and `fb_clear`. QEMU runs in curses mode (`-display curses`) so the text-mode framebuffer is shown in the terminal.

![Framebuffer test kernel](image-2.png)

![Framebuffer text after moving the cursor](image-3.png)

---

# Part 2

A key press travels through these stages:

```
keyboard -> PIC (IRQ1) -> CPU vector 33 -> IDT -> assembly stub
         -> interrupt_handler (C) -> scan code -> ASCII -> input buffer
         -> getc() -> readline() -> terminal command
```

## Task 1 - Keyboard input with interrupts

### The IDT
The IDT has one 8-byte descriptor per vector. Each holds the handler address split into a low and a high half, the code segment, and flags `0x8E` (present, ring 0, 32-bit interrupt gate). The structs are `__attribute__((packed))` so the compiler adds no padding. The code segment is read from `cs` instead of assuming a value.

```c
idt_descriptors[index].offset_low = address & 0xFFFF;
idt_descriptors[index].segment_selector = selector;
idt_descriptors[index].type_and_attr = 0x8E;
idt_descriptors[index].offset_high = (address >> 16) & 0xFFFF;
```

`lidt` loads the table. It needs a 6-byte pointer: the size minus one, and the address.

### Interrupt stubs
Each of the 48 vectors has a small assembly stub. Some CPU exceptions push an error code and the rest don't, so stubs for the second kind push a dummy 0. Every stub then pushes the vector number and jumps to one shared routine.

```nasm
common_interrupt_handler:
    pusha
    cld
    push dword [esp + 32]
    call interrupt_handler
    add esp, 4
    popa
    add esp, 8
    iretd
```

`pusha` saves 8 registers (32 bytes), so `[esp + 32]` is the vector number, which is passed to the C handler as its argument. After `popa`, `add esp, 8` removes the vector and error code, and `iretd` returns to the interrupted code.

### Remapping and masking the PIC
At power-on the PIC maps IRQ0-7 to vectors 8-15, which collide with CPU exceptions. `pic_remap` moves them to vectors 32-47, so the keyboard (IRQ1) arrives at vector 33.

```c
outb(PIC_1_DATA, offset1);
outb(PIC_2_DATA, offset2);
...
outb(PIC_1_DATA, 0xFD);     /* only IRQ1 unmasked */
outb(PIC_2_DATA, 0xFF);
```

**The bug I hit:** enabling interrupts with `sti` put the machine into an endless reboot loop. The timer (IRQ0) fires almost immediately, and I had no handler for it. A missing handler causes a general fault, then a double fault, then a triple fault, and a triple fault resets the CPU. Masking every IRQ except the keyboard stopped the timer from ever being delivered, which fixed it.

### The handler
```c
if (interrupt == INTERRUPTS_KEYBOARD) {
    while (inb(0x64) & 1) {
        u8int scan_code = keyboard_read_scan_code();
        u8int ascii = keyboard_scan_code_to_ascii(scan_code);
        if (ascii != 0) {
            input_push((char)ascii);
        }
    }
}
pic_acknowledge(interrupt);
```

The scan code is read from port `0x60`. The loop checks bit 0 of the status port `0x64` to drain every waiting byte. Key releases have bit 7 set and are ignored. The acknowledgement (end of interrupt) must always be sent, or the PIC never delivers another one. Any CPU exception (vector below 32) prints `CPU EXCEPTION nn` and halts, so a fault shows an error instead of rebooting.

![Typing at the prompt](image-6.png)

## Task 2 - Input buffer, getc and readline

The handler pushes characters into a circular buffer of 256 bytes instead of printing them.

```c
void input_push(char c)
{
    u32int next = (head + 1) % INPUT_BUFFER_SIZE;

    if (next == tail) {
        return;
    }
    buffer[head] = c;
    head = next;
}
```

- **Circular:** `head` and `tail` wrap with `%`, so memory is reused and nothing is moved.
- **Full versus empty:** one slot is always left unused. `head == tail` means empty, `head + 1 == tail` means full.
- **Overflow:** when the buffer is full the new character is dropped, which is safe because the interrupt handler can never wait.
- **Synchronisation:** only the interrupt handler writes `head` and only `getc` writes `tail`, and both are `volatile`, so they never write the same variable.

`getc` blocks until a character exists. It disables interrupts to check the buffer, so the check is not interrupted, and then uses `sti; hlt` to sleep:

```c
for (;;) {
    asm volatile("cli");
    if (head != tail) {
        break;
    }
    asm volatile("sti; hlt");
}
```

`sti` only takes effect after the next instruction, so an interrupt cannot arrive between the check and `hlt` and be missed. The CPU wakes on the keyboard interrupt and checks again.

`readline(buf, size)` calls `getc` until Enter. It stores at most `size - 1` characters so there is always room for the null terminator, handles backspace only for characters in the current line, so the prompt is never erased, and returns the length.

![readline test, typing and backspace](image-7.png)

![readline test, result after Enter](image-8.png)

## Task 3 - Terminal

The terminal prints `myos> `, reads a line, and runs the matching command. Commands are kept in a table:

```c
struct command
{
    const char *name;
    const char *help;
    void (*function)(char *args);
};
```

Parsing is done in place. Leading spaces are skipped, the first word is the command, the first space after it is replaced with a null terminator, and the rest of the line (after any spaces) is passed to the handler as its argument string. The command is looked up with a loop over the table.

| Command | Behaviour |
|---|---|
| `help` | Lists every command and its description from the table |
| `clear` | Clears the screen |
| `version` | Prints the OS version |
| `echo text` | Prints `text` |
| `shutdown` | Halts the CPU with interrupts off |

Empty input prints a new prompt, and an unknown command prints an error and a hint to use `help`.

The console scrolls when output reaches the bottom row, and moves the hardware cursor by writing to the VGA ports `0x3D4` and `0x3D5`.

![Terminal screenshot 1](image-9.png)

![Terminal screenshot 2](image-10.png)

![Terminal screenshot 3](image-11.png)

![Terminal screenshot 4](image-12.png)

![Terminal screenshot 5](image-13.png)

![Terminal screenshot 6](image-14.png)

## Testing

| Test | Expected | Result |
|---|---|---|
| `help` | Lists 5 commands | Pass |
| `echo hello world` | `hello world` | Pass |
| `version` | `ConnorOS v0.1` | Pass |
| `foo` | Unknown command message | Pass |
| Enter on an empty line | New prompt | Pass |
| Backspace | Deletes typed characters, never the prompt | Pass |
| Many commands | Screen scrolls | Pass |
| `clear` | Screen emptied | Pass |
| `shutdown` | System halts | Pass |

## Limitations
- No Shift or Caps Lock, so only lowercase letters and unshifted symbols can be typed
- No arrow keys or command history
- Characters typed while the buffer is full are dropped