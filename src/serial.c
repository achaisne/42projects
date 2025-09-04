#include "kernel.h"
#include "serial.h"

#define COM1_BASE 0x3F8

static int serial_tx_empty(void)
{
    // Line Status Register bit 5 = THRE (Transmit Holding Register Empty)
    return inb(COM1_BASE + 5) & 0x20;
}

int serial_can_read(void)
{
    // Line Status Register bit 0 = Data Ready
    return inb(COM1_BASE + 5) & 0x01;
}

char serial_read_char(void)
{
    while (!serial_can_read())
        ;
    char c = inb(COM1_BASE + 0);
    if (c == '\r')
        c = '\n';
    return c;
}

void serial_init(void)
{
    outb(COM1_BASE + 1, 0x00); // Disable interrupts
    outb(COM1_BASE + 3, 0x80); // Enable DLAB
    // Baud = 115200 / divisor; divisor=1 -> 115200 baud
    outb(COM1_BASE + 0, 0x01); // Divisor low byte
    outb(COM1_BASE + 1, 0x00); // Divisor high byte
    outb(COM1_BASE + 3, 0x03); // 8 bits, no parity, one stop bit
    outb(COM1_BASE + 2, 0xC7); // Enable FIFO, clear, 14-byte threshold
    outb(COM1_BASE + 4, 0x0B); // IRQs enabled, RTS/DSR set
}

void serial_write_char(char c)
{
    if (c == '\n')
    {
        // Convert LF -> CRLF for terminals
        while (!serial_tx_empty())
            ;
        outb(COM1_BASE + 0, '\r');
    }
    while (!serial_tx_empty())
        ;
    outb(COM1_BASE + 0, c);
}

void serial_write_str(const char *s)
{
    while (*s)
        serial_write_char(*s++);
}
