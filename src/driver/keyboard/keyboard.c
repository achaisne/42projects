#include "stdbool.h"
#include "PS2.h"
#include "UART.h"

char kernel_getchar(void)
{
    while (true)
    {
        if (uart_can_read())
            return uart_read_char();
        if (ps2_can_read())
        {
            char c = ps2_read_char();
            if (c)
                return c;
        }
    }
}
