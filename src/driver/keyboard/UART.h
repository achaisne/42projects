
/**
 * init UART/COM port
 */
#pragma once

#include "idt.h"

void uart_init();
void uart_write_char(unsigned char c);
void uart_write_str(const char *s);
int  uart_can_read();
unsigned  char uart_read_char();
void uart_interrupt_handler();
