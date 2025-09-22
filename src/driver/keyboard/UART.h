
/**
 * init UART/COM port
 */

#pragma once

#define COM1_BASE 0x3F8

#include <stdbool.h>

/**
 * Initialize the UART/COM port
 */
void uart_init(void);
/**
 * Write a char to the UART/COM port
 */
void uart_write_char(uint8_t c);
/**
 * Write a string to the UART/COM port
 */
void uart_write_str(const char *s);
/**
 * Returns true when the UART/COM is ready to transmit data
 */
bool uart_can_read(void);
/**
 * Read from the UART/COM port
 */
uint8_t uart_read_char(void);
