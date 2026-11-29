#include "kernel.h"
#include "UART.h"
#include "circular_queue.h"

static circular_queue_t uart_queue;

/**
 * @brief Returns non‑zero when the UART/COM is ready to transmit data
 */
bool uart_can_read()
{
    return (!circular_queue_is_empty(&uart_queue));
}

/**
 * @brief Read from the UART/COM port
 */
uint8_t uart_read_char()
{
    while (circular_queue_is_empty(&uart_queue))
        __asm__ volatile("hlt");
    uint8_t value = 0;
    circular_queue_dequeue(&uart_queue, &value);
    return value;
}

/**
 * @brief Returns non‑zero when the UART is ready to accept the next byte for
 * transmission
 */
static int is_serial_empty()
{
    return (inb(COM1_BASE + 5) & 0x20) != 0;
}

/**
 * @brief Write a char to the UART/COM port
 */
void uart_write_char(uint8_t c)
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
 * @brief Write a string to the UART/COM port
 */
void uart_write_str(const char *s)
{
    while (*s)
        uart_write_char(*s++);
}

/**
 * @brief Interrupt handler for UART/COM port
 */
void uart_interrupt_handler()
{
    while (inb(COM1_BASE + 5) & 0x01)
    {
        uint8_t c = inb(COM1_BASE + 0);
        if (c == '\r')
        {
            c = '\n';
        }
        else if (c == 0x7F)
        {
            // Convert DEL (0x7F) to backspace (0x08)
            c = '\b';
        }
        circular_queue_enqueue(&uart_queue, c);
    }
}

/**
 * @brief Init the uart port
 */
void uart_init()
{
    uart_queue.head = 0;
    uart_queue.tail = 0;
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
