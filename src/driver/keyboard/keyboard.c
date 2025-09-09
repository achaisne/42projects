#include "stdbool.h"
#include "PS2.h"
#include "UART.h"

ps2_key_event_t keyboard_read_event(void)
{
    while (true)
    {
        if (uart_can_read())
        {
            ps2_key_event_t ev = {0};
            ev.ascii = uart_read_char();
            return ev;
        }
        if (ps2_can_read())
        {
            ps2_key_event_t ev = ps2_read_event();
            if (ev.ascii || ev.special)
                return ev;
        }
    }
}
