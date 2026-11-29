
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

/**
 * @brief Initialize TTYs (virtual screens)
 */
void tty_init();

/**
 * @brief Print a character to the current TTY
 * @param c Character to print
 */
void tty_putc(uint8_t c);

/**
 * @brief Handle backspace in the current TTY
 */
void tty_backspace();

/**
 * @brief Print a string to the current TTY
 * @param str String to print
 */
void tty_putstr(const char *str);

/**
 * @brief Switch to a specific TTY (0 to NUM_TTYS-1)
 * @param n TTY index
 */
void tty_switch(int32_t n);

/**
 * @brief Get the index of the current TTY
 * @return Index of the active TTY
 */
int32_t tty_current();

/**
 * @brief Set text and background color for the current TTY
 * @param fg Foreground color
 * @param bg Background color
 */
void tty_set_color(uint8_t fg, uint8_t bg);

/**
 * @brief Clear the current TTY
 */
void tty_clear();

/**
 * @brief Refresh the current TTY display from its buffer (called by timer interrupt)
 */
void tty_refresh(void);
