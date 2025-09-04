
#ifndef KERNEL_H
#define KERNEL_H

#include <stdint.h>
#include <stdarg.h>

unsigned char inb(unsigned short port);
void outb(unsigned short port, unsigned char val);
void outw(unsigned short port, unsigned short val);

#endif // KERNEL_H
