#pragma once

#include <stdint.h>
#include <stdarg.h>

typedef union eflags_u
{
    uint32_t value; // raw 32-bit value
    struct
    {
        unsigned CF : 1; // carry
        unsigned : 1;
        unsigned PF : 1; // parity
        unsigned : 1;
        unsigned AF : 1; // adjust
        unsigned : 1;
        unsigned ZF : 1;   // zero
        unsigned SF : 1;   // sign
        unsigned TF : 1;   // trap
        unsigned IF : 1;   // interrupt enable
        unsigned DF : 1;   // direction
        unsigned OF : 1;   // overflow
        unsigned IOPL : 2; // I/O privilege level
        unsigned NT : 1;
        unsigned : 1;
        unsigned RF : 1;
        unsigned VM : 1;
        unsigned AC : 1;
        unsigned VIF : 1;
        unsigned VIP : 1;
        unsigned ID : 1; // CPUID bit
        unsigned : 10;   // reserved
    };
} eflags_t;

typedef struct generals_regs_s
{
    uint32_t eax, ebx, ecx, edx;
} generals_regs_t;

unsigned char inb(unsigned short port);
void outb(unsigned short port, unsigned char val);
void outw(unsigned short port, unsigned short val);
/**
 * Return 1 if CPUID instruction is supported
 */
int has_cpuid(void);

/**
 * Execute CPUID with given leaf/subleaf
 */
void cpuid(uint32_t leaf, uint32_t subleaf, generals_regs_t *out);
