
#pragma once

#define NUM_TTYS 4

#define VGA_BLACK 0x0
#define VGA_BLUE 0x1
#define VGA_GREEN 0x2
#define VGA_CYAN 0x3
#define VGA_RED 0x4
#define VGA_MAGENTA 0x5
#define VGA_BROWN 0x6
#define VGA_LIGHT_GRAY 0x7
#define VGA_DARK_GRAY 0x8
#define VGA_LIGHT_BLUE 0x9
#define VGA_LIGHT_GREEN 0xA
#define VGA_LIGHT_CYAN 0xB
#define VGA_LIGHT_RED 0xC
#define VGA_LIGHT_MAGENTA 0xD
#define VGA_LIGHT_BROWN 0xE
#define VGA_WHITE 0xF

#include "kernel.h"

// Initialize TTYs (virtual screens)
void tty_init(void);
// Print a character to the current TTY
void tty_putc(char c);
// Handle backspace
void tty_backspace(void);
// Print a string to the current TTY
void tty_putstr(const char *str);
// Switch to TTY (0 to NUM_TTYS-1)
void tty_switch(int n);
// Get the index of the current TTY
int tty_current(void);
// Set text and background color
void tty_set_color(char fg, char bg);
void tty_clear(void);
