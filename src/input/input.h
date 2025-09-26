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
 * @brief Read a line from any input source (keyboard, UART, ...).
 * @param buf Buffer to store the line
 * @param max_len Maximum buffer length
 * @return true if a line was read, false otherwise
 */
bool input_read_line(uint8_t *buf, uint32_t max_len);