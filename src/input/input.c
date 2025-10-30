#include "input.h"
#include "keyboard.h"
#include "driver/screen/tty.h"
#include "output/output.h"
#include "UART.h"
#include "lib/printk.h"
#include <stddef.h>

/**
 * @brief Read a line from any input source (keyboard, UART, ...).
 *        Listens to all sources and returns the first complete line received.
 * @param buf Buffer to store the line
 * @param max_len Maximum buffer length
 * @return true if a line was read, false otherwise
 */
bool input_read_line(uint8_t *buf, uint32_t max_len)
{
    uint32_t len = 0;
    enum
    {
        NONE,
        KEYBOARD,
        UART
    } active = NONE;
    while (buf[len] && len < max_len - 1)
    {
        len++;
    }
    bool first_uart_char = false;
    char pending_uart_char = 0;
    while (1)
    {
        if (active == NONE)
        {
            // On lit les deux sources pour détecter la première
            ps2_key_event_t kev = keyboard_read_event();
            if (kev.ascii >= 32 && kev.ascii < 127)
            {
                buf[len++] = kev.ascii;
                buf[len] = '\0';
                output_write_char(kev.ascii);
                active = KEYBOARD;
                continue;
            }
            char uchar = uart_read_char();
            if (uchar >= 32 && uchar < 127)
            {
                buf[len++] = uchar;
                output_write_char(uchar);
                pending_uart_char = uchar;
                active = UART;
                first_uart_char = true;
                continue;
            }
        }
        else if (active == KEYBOARD)
        {
            ps2_key_event_t kev = keyboard_read_event();
            if (kev.ascii == '\n' || kev.ascii == '\r')
            {
                buf[len] = '\0';
                output_write_str("\n");
                break;
            }
            else if (kev.ascii == '\b' && len > 0)
            {
                len--;
                buf[len] = '\0';
                tty_backspace();
                uart_write_char('\b');
                uart_write_char(' ');
                uart_write_char('\b');
            }
            else if (len < max_len - 1 && kev.ascii >= 32 && kev.ascii < 127)
            {
                buf[len++] = kev.ascii;
                buf[len] = '\0';
                output_write_char(kev.ascii);
            }
        }
        else if (active == UART)
        {
            char uchar;
            if (first_uart_char)
            {
                uchar = pending_uart_char;
                first_uart_char = false;
                // Ne pas afficher, déjà affiché lors de la détection initiale
                continue;
            }
            uchar = uart_read_char();
            // DEBUG: Affiche le code reçu
            printk("[UART:%02X]", (unsigned char)uchar);

            if (uchar == '\n' || uchar == '\r')
            {
                buf[len] = '\0';
                output_write_str("\r\n");
                break;
            }
            else if ((uchar == '\b' || uchar == 0x7F) && len > 0)
            {
                len--;
                buf[len] = '\0';
                output_write_str("\b \b");
            }
            else if (len < max_len - 1 && uchar >= 32 && uchar < 127)
            {
                buf[len++] = uchar;
                buf[len] = '\0';
                output_write_char(uchar);
            }
        }
    }
    return true;
}

/**
 * @brief Read a single character from input (blocking)
 * @return Character read from keyboard or UART
 * @note Blocks until a character is available
 */
char getchar(void)
{
    while (true)
    {
        // Check UART first for serial input
        if (uart_can_read())
        {
            return uart_read_char();
        }

        // Check keyboard
        if (ps2_can_read())
        {
            ps2_key_event_t ev = ps2_read_event();
            if (ev.ascii != 0)
            {
                return ev.ascii;
            }
        }

        // Wait for interrupt
        __asm__ volatile("hlt");
    }
}

/**
 * @brief Write a single character to output
 * @param c Character to write
 * @return Character written, or -1 on error
 */
int putchar(char c)
{
    output_write_char(c);
    return (unsigned char)c;
}

/**
 * @brief Read a line from input (blocking)
 * @param buf Buffer to store the line (null-terminated)
 * @param max_len Maximum buffer length (including null terminator)
 * @return Pointer to buffer on success, NULL on error
 * @note Handles backspace, echoes characters, stops at newline
 */
char *get_line(char *buf, uint32_t max_len)
{
    if (buf == NULL || max_len == 0)
    {
        return NULL;
    }

    uint32_t len = 0;
    buf[0] = '\0';

    while (len < max_len - 1)
    {
        char c = getchar();

        // Handle newline (Enter key)
        if (c == '\n' || c == '\r')
        {
            buf[len] = '\0';
            putchar('\n');
            break;
        }

        // Handle backspace
        if (c == '\b' || c == 0x7F)
        {
            if (len > 0)
            {
                len--;
                buf[len] = '\0';

                // Erase character on screen: backspace, space, backspace
                putchar('\b');
                putchar(' ');
                putchar('\b');
            }
            continue;
        }

        // Handle printable characters
        if (c >= 32 && c < 127)
        {
            buf[len++] = c;
            buf[len] = '\0';
            putchar(c); // Echo character
        }
    }

    return buf;
}

/**
 * @brief Check if input is available (non-blocking)
 * @return true if character is available to read, false otherwise
 */
bool input_available(void)
{
    return (uart_can_read() || ps2_can_read());
}

/**
 * @brief Flush input buffer (discard pending characters)
 */
void input_flush(void)
{
    // Discard all pending characters from UART
    while (uart_can_read())
    {
        (void)uart_read_char();
    }

    // Discard all pending characters from keyboard
    while (ps2_can_read())
    {
        (void)ps2_read_event();
    }
}
