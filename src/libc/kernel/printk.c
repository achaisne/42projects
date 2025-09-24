#include <stdarg.h>
#include "printk.h"
#include "tty.h"
#include "UART.h"

static void print_char(uint8_t c)
{
    tty_putc(c);
    uart_write_char(c);
}

static void print_str(const char *s)
{
    tty_putstr(s);
    uart_write_str(s);
}

static void print_dec(int32_t n, int32_t padding, uint8_t pad_char, int32_t force_sign)
{
    uint8_t numbuf[16];
    int32_t num_i = 0;
    uint32_t u = n;
    int32_t neg = 0;
    if (n < 0)
    {
        neg = 1;
        u = (uint32_t)(-(n + 1)) + 1;
    }
    if (u == 0)
    {
        numbuf[num_i++] = '0';
    }
    else
    {
        while (u > 0)
        {
            numbuf[num_i++] = '0' + (u % 10);
            u /= 10;
        }
    }
    for (int32_t j = 0; j < num_i / 2; j++)
    {
        uint8_t tmp = numbuf[j];
        numbuf[j] = numbuf[num_i - 1 - j];
        numbuf[num_i - 1 - j] = tmp;
    }
    numbuf[num_i] = '\0';

    int32_t sign = (neg || force_sign);
    int32_t total_len = num_i + (sign ? 1 : 0);
    int32_t pad_len = (padding > total_len) ? (padding - total_len) : 0;

    char buf[20];
    int32_t i = 0;
    if (neg)
        buf[i++] = '-';
    else if (force_sign)
        buf[i++] = '+';
    for (int32_t j = 0; j < pad_len; j++)
        buf[i++] = pad_char;
    for (int j = 0; j < num_i; j++)
        buf[i++] = numbuf[j];
    buf[i] = '\0';
    print_str(buf);
}

static void print_udec(unsigned int n, int padding, char pad_char)
{
    char buf[16];
    int i = 0;
    unsigned int u = n;
    if (u == 0)
    {
        buf[i++] = '0';
    }
    else
    {
        while (u > 0)
        {
            buf[i++] = '0' + (u % 10);
            u /= 10;
        }
    }
    int num_digits = i;
    while (num_digits < padding)
    {
        buf[i++] = pad_char;
        num_digits++;
    }
    for (int j = 0; j < i / 2; j++)
    {
        char tmp = buf[j];
        buf[j] = buf[i - 1 - j];
        buf[i - 1 - j] = tmp;
    }
    buf[i] = '\0';
    print_str(buf);
}

static void print_hex(unsigned int n, int prefix, int padding)
{
    char buf[20];
    int i = 0;
    int start = 0;
    if (prefix)
    {
        buf[i++] = '0';
        buf[i++] = 'x';
        start = i;
    }
    int num_digits = 0;
    unsigned int tmp = n;
    if (n == 0)
    {
        buf[i++] = '0';
        num_digits = 1;
    }
    else
    {
        while (tmp > 0)
        {
            int d = tmp & 0xF;
            buf[i++] = (d < 10) ? ('0' + d) : ('a' + d - 10);
            tmp >>= 4;
            num_digits++;
        }
    }
    while (num_digits < padding)
    {
        buf[i++] = '0';
        num_digits++;
    }
    for (int j = 0; j < num_digits / 2; j++)
    {
        char tmpc = buf[start + j];
        buf[start + j] = buf[start + num_digits - 1 - j];
        buf[start + num_digits - 1 - j] = tmpc;
    }
    buf[i] = '\0';
    print_str(buf);
}

void printk(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    for (const char *p = fmt; *p; ++p)
    {
        if (*p == '%')
        {
            ++p;
            int prefix = 0;
            int padding = 0;
            char pad_char = ' ';
            int force_sign = 0;
            if (*p == '#')
            {
                prefix = 1;
                ++p;
            }
            if (*p == '+')
            {
                force_sign = 1;
                ++p;
            }
            if (*p == '0')
            {
                pad_char = '0';
                ++p;
            }
            while (*p >= '0' && *p <= '9')
            {
                padding = padding * 10 + (*p - '0');
                ++p;
            }
            if (*p == 's')
                print_str(va_arg(args, const char *));
            else if (*p == 'c')
                print_char(va_arg(args, int));
            else if (*p == 'd')
                print_dec(va_arg(args, int), padding, pad_char, force_sign);
            else if (*p == 'u')
                print_udec(va_arg(args, unsigned int), padding, pad_char);
            else if (*p == 'x')
                print_hex(va_arg(args, unsigned int), prefix, padding);
            else if (*p == '%')
                print_char('%');
            else if (*p == 'C')
            {
                char bg = *(p + 1);
                char fg = *(p + 2);
                if (((bg >= '0' && bg <= '9') || (bg >= 'A' && bg <= 'F') || (bg >= 'a' && bg <= 'f')) &&
                    ((fg >= '0' && fg <= '9') || (fg >= 'A' && fg <= 'F') || (fg >= 'a' && fg <= 'f')))
                {
                    int bg_val = (bg >= '0' && bg <= '9') ? bg - '0' : ((bg & ~0x20) - 'A' + 10);
                    int fg_val = (fg >= '0' && fg <= '9') ? fg - '0' : ((fg & ~0x20) - 'A' + 10);
                    tty_set_color(fg_val, bg_val);
                    p += 2;
                }
                else
                {
                    print_char('%');
                    print_char('C');
                }
            }
            else
            {
                print_char('%');
                print_char(*p);
            }
        }
        else
            print_char(*p);
    }
    va_end(args);
}
