
/**
 * init UART/COM port
 */

#pragma once

#define COM1_BASE 0x3F8

#include "idt.h"
#include <stdbool.h>

/**
 * @brief Initialize the UART/COM port
 */
void uart_init();

/**
 * @brief Write a character to the UART/COM port
 * @param c Character to write
 */
void uart_write_char(uint8_t c);

/**
 * @brief Write a string to the UART/COM port
 * @param s String to write
 */
void uart_write_str(const char *s);

/**
 * @brief Check if UART/COM port is ready to read
 * @return true if ready, false otherwise
 */
bool uart_can_read();

/**
 * @brief Read a character from the UART/COM port
 * @return Character read
 */
uint8_t uart_read_char();

/**
 * @brief UART/COM port interrupt handler (IRQ4)
 */
void uart_interrupt_handler(void);

/**
 * @brief Interrupt handler for UART/COM port
 */
void uart_interrupt_handler();
