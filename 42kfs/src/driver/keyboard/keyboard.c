#include "interrupts.h"
#include "PS2.h"
#include "UART.h"
#include "pic.h"
#include "vectors_references.h"
#include "keyboard_config.h"

static void keyboard_interrupt_handler(interrupt_frame_t *frame);

/**
 * @brief Read a key event from keyboard (UART or PS/2)
 * @return Key event structure
 */
ps2_key_event_t keyboard_read_event()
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

/**
 * @brief Initialize keyboard drivers and set up interrupts
 */
void keyboard_init()
{
    ps2_init();
    uart_init();

    // Auto-detect and set keyboard layout
    keyboard_autodetect_layout();

    set_idt_handler(IRQ_KEYBOARD, keyboard_interrupt_handler);
    set_idt_handler(IRQ_SERIAL1, keyboard_interrupt_handler);
    pic_enable_irq(1);
    pic_enable_irq(4);
}

/**
 * keyboard interupt handler
 * @param frame interrupt_frame_t ptr representing the interupt
 */
static void keyboard_interrupt_handler(interrupt_frame_t *frame)
{
    if (frame->int_no == IRQ_KEYBOARD)
        ps2_interrupt_handler(frame);
    else if (frame->int_no == IRQ_SERIAL1)
        uart_interrupt_handler();
    pic_send_eoi(frame->int_no);
}