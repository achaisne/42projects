#pragma once

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief Input source type (keyboard, UART, ...)
 */
typedef enum
{
    INPUT_SOURCE_KEYBOARD = 0,
    INPUT_SOURCE_UART = 1,
    // Extendable for other sources
} input_source_t;

/**
 * @brief Read a single character from input (blocking)
 * @return Character read from keyboard or UART
 * @note Blocks until a character is available
 */
char getchar(void);

/**
 * @brief Write a single character to output
 * @param c Character to write
 * @return Character written, or -1 on error
 */
int putchar(char c);

/**
 * @brief Read a line from input (blocking)
 * @param buf Buffer to store the line (null-terminated)
 * @param max_len Maximum buffer length (including null terminator)
 * @return Pointer to buffer on success, NULL on error
 * @note Handles backspace, echoes characters, stops at newline
 */
char *get_line(char *buf, uint32_t max_len);

/**
 * @brief Read a line from any input source (keyboard, UART, ...).
 * @param buf Buffer to store the line
 * @param max_len Maximum buffer length
 * @return true if a line was read, false otherwise
 */
bool input_read_line(uint8_t *buf, uint32_t max_len);

/**
 * @brief Check if input is available (non-blocking)
 * @return true if character is available to read, false otherwise
 */
bool input_available(void);

/**
 * @brief Flush input buffer (discard pending characters)
 */
void input_flush(void);