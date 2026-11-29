#include <stdarg.h>
#include "printk.h"
#include "driver/screen/tty.h"
#include "UART.h"

static void print_char(uint8_t c)
{
    if (c == '\b')
    {
        // Backspace: just move cursor back on TTY, send \b to UART
        // The caller is responsible for the erase sequence (\b space \b)
        tty_backspace();
        uart_write_char('\b');
    }
    else
    {
        tty_putc(c);
        uart_write_char(c);
    }
}

static void print_str(const char *s)
{
    tty_putstr(s);
    uart_write_str(s);
}

/**
 * @brief Print a signed decimal integer with optional padding and sign
 * @param n Value to print
 * @param padding Minimum width
 * @param pad_char Padding character
 * @param force_sign Print '+' for positive values
 */
static void print_dec(int32_t n, int32_t padding, uint8_t pad_char, int32_t force_sign)
{
    char buf[20];
    int32_t i = 0;
    int32_t neg = (n < 0);
    uint32_t u = neg ? (uint32_t)(-n) : (uint32_t)n;
    // Prepare number string (reverse)
    int32_t num_i = 0;
    char numbuf[16];
    if (u == 0)
    {
        numbuf[num_i++] = '0';
    }
    else
    {
        while (u > 0 && num_i < 15)
        {
            numbuf[num_i++] = '0' + (u % 10);
            u /= 10;
        }
    }
    // Compute sign and padding
    int32_t sign_len = (neg || force_sign) ? 1 : 0;
    int32_t total_len = num_i + sign_len;
    int32_t pad_len = (padding > total_len) ? (padding - total_len) : 0;
    // Add sign
    if (neg)
        buf[i++] = '-';
    else if (force_sign)
        buf[i++] = '+';
    // Add padding
    for (int32_t j = 0; j < pad_len; j++)
        buf[i++] = pad_char;
    // Add digits (reverse)
    for (int32_t j = num_i - 1; j >= 0; j--)
        buf[i++] = numbuf[j];
    buf[i] = '\0';
    print_str(buf);
}

/**
 * @brief Print an unsigned decimal integer with optional padding
 * @param n Value to print
 * @param padding Minimum width
 * @param pad_char Padding character
 */
static void print_udec(uint32_t n, int32_t padding, uint8_t pad_char)
{
    char buf[20];
    int32_t num_i = 0;
    char numbuf[16];
    if (n == 0)
    {
        numbuf[num_i++] = '0';
    }
    else
    {
        uint32_t u = n;
        while (u > 0 && num_i < 15)
        {
            numbuf[num_i++] = '0' + (u % 10);
            u /= 10;
        }
    }
    int32_t pad_len = (padding > num_i) ? (padding - num_i) : 0;
    int32_t i = 0;
    for (int32_t j = 0; j < pad_len; j++)
        buf[i++] = pad_char;
    for (int32_t j = num_i - 1; j >= 0; j--)
        buf[i++] = numbuf[j];
    buf[i] = '\0';
    print_str(buf);
}

/**
 * @brief Print an unsigned integer in hexadecimal with optional prefix and padding
 * @param n Value to print
 * @param prefix Print "0x" prefix
 * @param padding Minimum width (digits)
 */
static void print_hex(uint32_t n, uint8_t prefix, int32_t padding)
{
    char buf[24];
    int32_t i = 0;
    if (prefix)
    {
        buf[i++] = '0';
        buf[i++] = 'x';
    }
    char numbuf[16];
    int32_t num_i = 0;
    if (n == 0)
    {
        numbuf[num_i++] = '0';
    }
    else
    {
        uint32_t tmp = n;
        while (tmp > 0 && num_i < 15)
        {
            uint8_t d = tmp & 0xF;
            numbuf[num_i++] = (d < 10) ? ('0' + d) : ('a' + d - 10);
            tmp >>= 4;
        }
    }
    int32_t pad_len = (padding > num_i) ? (padding - num_i) : 0;
    for (int32_t j = 0; j < pad_len; j++)
        buf[i++] = '0';
    for (int32_t j = num_i - 1; j >= 0; j--)
        buf[i++] = numbuf[j];
    buf[i] = '\0';
    print_str(buf);
}

/**
 * @brief Kernel-level printf-like function for formatted output.
 * @param fmt Format string
 * @param ... Variable arguments for formatting
 */
void printk(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    for (const char *p = fmt; *p; ++p)
    {
        if (*p != '%')
        {
            print_char((uint8_t)*p);
            continue;
        }
        ++p;
        // Flags and padding
        uint8_t prefix = 0;
        uint8_t force_sign = 0;
        uint8_t pad_char = ' ';
        int32_t padding = 0;
        while (*p == '#' || *p == '+' || *p == '0')
        {
            if (*p == '#')
            {
                prefix = 1;
            }
            else if (*p == '+')
            {
                force_sign = 1;
            }
            else if (*p == '0')
            {
                pad_char = '0';
            }
            ++p;
        }
        while (*p >= '0' && *p <= '9')
        {
            padding = padding * 10 + (*p - '0');
            ++p;
        }
        // Format specifier
        switch (*p)
        {
        case 's':
            print_str(va_arg(args, const char *));
            break;
        case 'c':
            print_char((uint8_t)va_arg(args, int));
            break;
        case 'd':
            print_dec(va_arg(args, int32_t), padding, pad_char, force_sign);
            break;
        case 'u':
            print_udec(va_arg(args, uint32_t), padding, pad_char);
            break;
        case 'x':
            print_hex(va_arg(args, uint32_t), prefix, padding);
            break;
        case 'p':
            print_hex((uint32_t)va_arg(args, void *), 1, 8);
            break;
        case '%':
            print_char('%');
            break;
        case 'C':
        {
            char bg = *(p + 1);
            char fg = *(p + 2);
            if (((bg >= '0' && bg <= '9') || (bg >= 'A' && bg <= 'F') || (bg >= 'a' && bg <= 'f')) &&
                ((fg >= '0' && fg <= '9') || (fg >= 'A' && fg <= 'F') || (fg >= 'a' && fg <= 'f')))
            {
                int32_t bg_val = (bg >= '0' && bg <= '9') ? bg - '0' : ((bg & ~0x20) - 'A' + 10);
                int32_t fg_val = (fg >= '0' && fg <= '9') ? fg - '0' : ((fg & ~0x20) - 'A' + 10);
                tty_set_color(fg_val, bg_val);
                p += 2;
            }
            else
            {
                print_char('%');
                print_char('C');
            }
            break;
        }
        default:
            print_char('%');
            print_char((uint8_t)*p);
            break;
        }
    }
    va_end(args);
}
