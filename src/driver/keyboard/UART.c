#include "kernel.h"
#include "UART.h"
#include "circular_queue.h"

#define COM1_BASE 0x3F8
#define UART_RX_QUEUE_SIZE 64

circular_queue_t circular_queue;

/**
 * Returns non‑zero when the UART/COM is ready to transmit data
 */
int uart_can_read(void)
{
    return (!circular_queue_is_empty(&circular_queue));
}

/**
 * Read from the UART/COM port
 */
char uart_read_char(void)
{
    while (circular_queue_is_empty(&circular_queue))
        __asm__ volatile("hlt");
    char c = circular_queue_dequeue(&circular_queue);
    return c;
}

/**
 *  Returns non‑zero when the UART is ready to accept the next byte for transmission
 */
static int is_serial_empty(void)
{
    return inb(COM1_BASE + 5) & 0x20;
}

/**
 * Write a char to the UART/COM port
 */
void uart_write_char(char c)
{
    if (c == '\n')
    {
        while (!is_serial_empty())
        {
            // spin
        }
        outb(COM1_BASE + 0, '\r');
    }
    while (!is_serial_empty())
    {
        // spin
    }
    outb(COM1_BASE + 0, c);
}

/**
 * Write a string to the UART/COM port
 */
void uart_write_str(const char *s)
{
    while (*s)
        uart_write_char(*s++);
}

/**
 * handler for uart port interupt
 */
void uart_interrupt_handler()
{
    while (inb(COM1_BASE + 5) & 0x01)
    {
        char c = inb(COM1_BASE + 0);
        if (c == '\r')
            c = '\n';
        circular_queue_enqueue(&circular_queue, c);
    }
}

/**
 * init the uart port
 */
void uart_init(void)
{
    circular_queue.head = 0;
    circular_queue.tail = 0;
    outb(COM1_BASE + 1, 0x00); // Disable interrupts during setup
    outb(COM1_BASE + 3, 0x80); // Enable DLAB
    outb(COM1_BASE + 0, 0x01); // Divisor low byte (115200 / 1 = 115200 baud)
    outb(COM1_BASE + 1, 0x00); // Divisor high byte
    outb(COM1_BASE + 3, 0x03); // 8 bits, no parity, one stop bit
    outb(COM1_BASE + 2, 0xC7); // Enable FIFO, clear, 14-byte threshold
    outb(COM1_BASE + 4, 0x0B); // IRQs enabled, RTS/DSR set
    outb(COM1_BASE + 1, 0x01); // Enable received data available interrupt
    (void)inb(COM1_BASE + 5);  // Clear line status
    (void)inb(COM1_BASE + 0);  // Clear data register
}
