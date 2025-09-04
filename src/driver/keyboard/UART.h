#ifndef SERIAL_H
#define SERIAL_H

/**
 * init UART/COM port
 */
void uart_init(void);
/**
 * Write a char to the UART/COM port
 */
void uart_write_char(char c);
/**
 * Write a string to the UART/COM port
 */
void uart_write_str(const char *s);
/**
 * Returns non‑zero when the UART/COM is ready to transmit data
 */
int  uart_can_read(void);
/**
 * Read from the UART/COM port
 */
char uart_read_char(void);

#endif // SERIAL_H
