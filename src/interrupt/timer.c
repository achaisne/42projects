#include "timer.h"
#include "architecture/x86.h"

#define PIT_FREQUENCY 1193182
#define PIT_COMMAND_PORT 0x43
#define PIT_CHANNEL0_PORT 0x40

void timer_init(uint32_t frequency)
{
    if (frequency == 0)
    {
        frequency = 100;
    }
    uint16_t divisor = (uint16_t)(PIT_FREQUENCY / frequency);
    // Command: channel 0, lobyte/hibyte, mode 3 (square wave)
    outb(PIT_COMMAND_PORT, 0x36);
    // Send divisor lobyte
    outb(PIT_CHANNEL0_PORT, (uint8_t)(divisor & 0xFF));
    // Send divisor hibyte
    outb(PIT_CHANNEL0_PORT, (uint8_t)((divisor >> 8) & 0xFF));
}
