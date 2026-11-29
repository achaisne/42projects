#include "interrupts.h"
#include "pic.h"
#include "driver/screen/tty.h"
#include "process/scheduler.h"

#include "printk.h"

/**
 * @brief Timer interrupt handler (IRQ0)
 * @param frame Interrupt frame
 */
void timer_interrupt_handler(interrupt_frame_t *frame)
{
    (void)frame;
    // printk("TICK\n");
    tty_refresh();

    // Call scheduler tick for process scheduling
    scheduler_tick();

    pic_send_eoi(32); // IRQ0 vecteur = 32
}
