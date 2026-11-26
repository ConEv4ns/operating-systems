# Worksheet 1 - An Echo of Assembler

## Introduction
This worksheet covers basic x86 (32-bit) assembly using NASM, linked with a small C driver. It includes user input, loops and conditionals, arrays, and building with a Makefile.

**Collaboration and AI use:** I worked individually. I used an AI assistant (Claude) to help check my work and tidy this README. *(Edit this line so it is accurate for you.)*

## How programs are built
Each program defines `asm_main`, which `driver.c` calls from C. The assembly is built with `nasm -f elf` and linked with `driver.o` and `asm_io.o` using `gcc -m32`, since the server is 64-bit but the programs are 32-bit.

```
nasm -f elf task1.asm -o task1.o
nasm -f elf asm_io.asm -o asm_io.o
gcc -m32 -c driver.c -o driver.o
gcc -m32 driver.o task1.o asm_io.o -o task1
```

---

## Task 1

### Task 1.1 - Adding two integers
Two integers stored in global memory are added and the result is printed with `print_int`.

```nasm
mov eax, [integer1]
add eax, [integer2]
mov [result], eax
```

![Task 1.1 source](image.png)

![Task 1.1 output](image-2.png)

**How it works:** `integer1` and `integer2` live in `.data`. The square brackets load the value at that address rather than the address itself. The sum is stored in `result` in `.bss`, then loaded into `eax` for `print_int`. Every program wraps its body in `enter 0,0` / `pusha` and `popa` / `leave` / `ret`, so the C caller's registers and stack frame are preserved.

### Task 1.2 - User input and summation
Two integers are read from the user, added, and printed.

```nasm
call read_int
mov [integer1], eax

call read_int
mov [integer2], eax
```

![Task 1.2 source](image-1.png)

![Task 1.2 output](image-3.png)

**How it works:** `read_int` returns the number in `eax` (cdecl calling convention), so each result is stored straight into memory.

---

## Task 2

### Task 2.1 - Name, loop and validation
The program asks for the user's name and a number. If the number is greater than 50 and less than 100, it prints a welcome message that many times; otherwise it prints an error.

```nasm
cmp eax, 50
jle invalid

cmp eax, 100
jge invalid
```

![Task 2.1 valid input](image-8.png)

![Task 2.1 too low](image-4.png)

![Task 2.1 too high](image-5.png)

![Task 2.1 boundary value](image-6.png)

**How it works:** the name is read one character at a time with `read_char` until a newline, then null-terminated so `print_string` can print it. Compare-and-jump instructions test the range before the loop. The `loop` instruction decrements `ecx` and jumps back while it is non-zero, so `ecx` holds the repeat count.

### Task 2.2 - Array summation
An array of 100 elements is filled with 1 to 100 and then summed.

```nasm
mov [array + ecx*4], eax
```

![Task 2.2 source](image-9.png)

![Task 2.2 output](image-7.png)

**How it works:** one loop fills the array and a second adds each element into `ebx`. Each element is a 4-byte dword, so the index in `ecx` is multiplied by 4. The expected result is 5050.

### Task 2.3 - Summing a selected range
The user enters a start and an end position. The program checks that `1 <= start <= end <= 100` and prints the sum of that range.

```nasm
mov eax, [start]
cmp eax, 1
jl invalid

cmp eax, [finish]
jg invalid
```

![Task 2.3 output](image-10.png)

**How it works:** the 1-based positions are converted to array indexes by subtracting 1. The loop adds `array[ecx]` while `ecx <= edx`. Invalid ranges jump to an error message before any array access, so the program never reads outside the array.

---

## Task 3 - Makefile
A Makefile in the repo root builds every program, with `all` as the default target.

```
make
```

![Makefile build](image-11.png)

The Makefile has targets for `task1`, `task1_2`, `task2_1`, `task2_2` and `task2_3`. Running `make` a second time rebuilds nothing, because make only rebuilds files whose sources have changed.

## Reflection
- NASM syntax and the `.data`, `.bss` and `.text` segments
- Registers versus memory operands
- Calling convention: C calls `asm_main`, and assembly calls the I/O library
- Loops and conditionals using `cmp`, conditional jumps and `loop`
- Indexing arrays in assembly
- Automating builds with make