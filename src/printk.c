#include "printk.h"
#include "tty.h"
#include "serial.h"
#include <stdarg.h>

static void print_char(char c)
{
    tty_putc(c);
    serial_write_char(c);
}

static void print_str(const char *s)
{
    tty_putstr(s);
    serial_write_str(s);
}

static void print_dec(int n)
{
    char buf[12];
    int i = 0;
    unsigned int u = n;
    int neg = 0;

    if (n < 0)
    {
        neg = 1;
        u = (unsigned int)(-(n + 1)) + 1;
    }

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
        if (neg)
            buf[i++] = '-';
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

static void print_hex(unsigned int n)
{
    char buf[11];
    int i = 0;
    if (n == 0)
    {
        print_str("0x0");
        return;
    }
    buf[i++] = '0';
    buf[i++] = 'x';
    int start = i;
    while (n > 0)
    {
        int d = n & 0xF;
        buf[i++] = (d < 10) ? ('0' + d) : ('a' + d - 10);
        n >>= 4;
    }
    for (int j = 0; j < (i - start) / 2; j++)
    {
        char tmp = buf[start + j];
        buf[start + j] = buf[i - 1 - j];
        buf[i - 1 - j] = tmp;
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
            if (*p == 's')
            {
                print_str(va_arg(args, const char *));
            }
            else if (*p == 'c')
            {
                print_char(va_arg(args, int));
            }
            else if (*p == 'd')
            {
                print_dec(va_arg(args, int));
            }
            else if (*p == 'x')
            {
                print_hex(va_arg(args, unsigned int));
            }
            else if (*p == '%')
            {
                print_char('%');
            }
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
        {
            print_char(*p);
        }
    }
    va_end(args);
}
