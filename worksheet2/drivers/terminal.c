#include "terminal.h"
#include "console.h"
#include "input.h"

#define LINE_MAX 128

struct command
{
    const char *name;
    const char *help;
    void (*function)(char *args);
};

static void cmd_help(char *args);
static void cmd_clear(char *args);
static void cmd_version(char *args);
static void cmd_echo(char *args);
static void cmd_shutdown(char *args);

static const struct command commands[] = {
    {"help", "show available commands", cmd_help},
    {"clear", "clear the screen", cmd_clear},
    {"version", "show the OS version", cmd_version},
    {"echo", "print the given text", cmd_echo},
    {"shutdown", "halt the system", cmd_shutdown}
};

#define COMMAND_COUNT (sizeof(commands) / sizeof(commands[0]))

static u32int str_equal(const char *a, const char *b)
{
    while (*a && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;
}

static void cmd_help(char *args)
{
    u32int i;

    (void)args;
    console_puts("Available commands:\n");
    for (i = 0; i < COMMAND_COUNT; i++) {
        console_puts("  ");
        console_puts(commands[i].name);
        console_puts(" - ");
        console_puts(commands[i].help);
        console_putc('\n');
    }
}

static void cmd_clear(char *args)
{
    (void)args;
    console_clear();
}

static void cmd_version(char *args)
{
    (void)args;
    console_puts("ConnorOS v0.1\n");
}

static void cmd_echo(char *args)
{
    console_puts(args);
    console_putc('\n');
}

static void cmd_shutdown(char *args)
{
    (void)args;
    console_puts("System halted. It is safe to quit QEMU.\n");
    for (;;) {
        asm volatile("cli; hlt");
    }
}

/* splits the line in place: the first word is the command, the rest is its arguments */
static void execute(char *line)
{
    char *args;
    u32int i;

    while (*line == ' ') {
        line++;
    }
    if (*line == 0) {
        return;
    }

    args = line;
    while (*args && *args != ' ') {
        args++;
    }
    if (*args) {
        *args = 0;              /* terminate the command word */
        args++;
        while (*args == ' ') {
            args++;
        }
    }

    for (i = 0; i < COMMAND_COUNT; i++) {
        if (str_equal(commands[i].name, line)) {
            commands[i].function(args);
            return;
        }
    }

    console_puts("Unknown command: ");
    console_puts(line);
    console_puts("\nType 'help' for a list of commands.\n");
}

void terminal_run(void)
{
    char line[LINE_MAX];

    for (;;) {
        console_puts("myos> ");
        readline(line, LINE_MAX);
        execute(line);
    }
}