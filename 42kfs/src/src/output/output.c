#include "output.h"
#include "printk.h"
#include "UART.h"
#include <stddef.h>

/**
 * @brief Write a character to all output devices (screen, UART, ...).
 * @param c Character to write
 */
void output_write_char(char c)
{
    printk("%c", c);
}

/**
 * @brief Write a string to all output devices.
 * @param s Null-terminated string to write
 */
void output_write_str(const char *s)
{
    printk("%s", s);
    uart_write_str(s);
}

/**
 * @brief Write a buffer with specified length to all output devices
 * @param buf Buffer to write
 * @param len Number of bytes to write
 */
void output_write_buf(const char *buf, uint32_t len)
{
    if (buf == NULL)
    {
        return;
    }

    for (uint32_t i = 0; i < len; ++i)
    {
        output_write_char(buf[i]);
    }
}

/**
 * @brief Write a line (string + newline) to all output devices
 * @param s Null-terminated string to write
 */
void output_write_line(const char *s)
{
    output_write_str(s);
    output_write_char('\n');
}

/**
 * @brief Erase the last character on all output devices (backspace)
 * Sends the backspace sequence to properly erase a character on both TTY and UART
 */
void output_backspace(void)
{
    // Efface visuellement un caractère sur UART et TTY
    printk("\b \b");
}
