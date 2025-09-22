#include "interrupts.h"
#include "PS2.h"
#include "UART.h"
#include "pic.h"

void keyboard_init(void)
{
    ps2_init();
    set_idt_handler(0x20 + 1, ps2_interrupt_handler);
    desable_irq(1);
}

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
            return ps2_read_event();
        __asm__ volatile("hlt");
    }
}
