
#ifndef KERNEL_H
#define KERNEL_H

#include <stdint.h>
#include <stdarg.h>
#include <stdbool.h>

unsigned char inb(unsigned short port);
void outb(unsigned short port, unsigned char val);
void outw(unsigned short port, unsigned short val);
char kernel_getchar(void);

#endif // KERNEL_H
