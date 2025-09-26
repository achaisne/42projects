#pragma once

#include <stdint.h>

/**
 * @brief Write a character to all output devices (screen, UART, ...).
 */
void output_write_char(char c);

/**
 * @brief Write a string to all output devices.
 */
void output_write_str(const char *s);
