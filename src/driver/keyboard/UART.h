
/**
 * init UART/COM port
 */
#pragma once

#include "idt.h"

void uart_init(void);
void uart_write_char(char c);
void uart_write_str(const char *s);
int  uart_can_read(void);
char uart_read_char(void);
void uart_interrupt_handler();
