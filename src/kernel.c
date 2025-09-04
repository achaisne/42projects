#include "kernel.h"
#include "keyboard.h"
#include "printk.h"
#include "serial.h"

void outw(unsigned short port, unsigned short val)
{
    __asm__ volatile("outw %0, %1" : : "a"(val), "Nd"(port));
}

unsigned char inb(unsigned short port)
{
    unsigned char ret;
    __asm__ volatile("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

void outb(unsigned short port, unsigned char val)
{
    __asm__ volatile("outb %0, %1" : : "a"(val), "Nd"(port));
}

char kernel_getchar(void)
{
    for (;;)
    {
        if (serial_can_read())
            return serial_read_char();

        // Check keyboard controller status (OBF bit)
        if (inb(0x64) & 0x01)
            return keyboard_getchar();
    }
}
