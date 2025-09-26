#include "output.h"
#include "printk.h"
#include "UART.h"

void output_write_char(char c)
{
    printk("%c", c);
}

void output_write_str(const char *s)
{
    printk("%s", s);
    uart_write_str(s);
}
