#include "kernel.h"
#include "serial.h"

#define COM1_BASE 0x3F8

void serial_init(void)
{
    outb(COM1_BASE + 1, 0x00); // Disable interrupts
    outb(COM1_BASE + 3, 0x80); // Enable DLAB
    outb(COM1_BASE + 0, 0x01); // Divisor low byte
    outb(COM1_BASE + 1, 0x00); // Divisor high byte
    outb(COM1_BASE + 3, 0x03); // 8 bits, no parity, one stop bit
    outb(COM1_BASE + 2, 0xC7); // Enable FIFO, clear, 14-byte threshold
    outb(COM1_BASE + 4, 0x0B); // IRQs enabled, RTS/DSR set
}

int serial_can_read(void)
{
    return inb(COM1_BASE + 5) & 0x01;
}

char serial_read_char(void)
{
    while (!serial_can_read())
    {
        // spin (should not)
    }
    char c = inb(COM1_BASE + 0);
    if (c == '\r')
        c = '\n';
    return c;
}

/**
 *  Returns non‑zero when the UART is ready to accept the next byte for transmission
 */
static int serial_tx_empty(void)
{
    return inb(COM1_BASE + 5) & 0x20;
}

void serial_write_char(char c)
{
    if (c == '\n')
    {
        while (!serial_tx_empty())
        {
            // spin
        }
        outb(COM1_BASE + 0, '\r');
    }
    while (!serial_tx_empty())
    {
        // spin lock
    }
    outb(COM1_BASE + 0, c);
}

void serial_write_str(const char *s)
{
    while (*s)
        serial_write_char(*s++);
}
