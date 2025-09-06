#include "kernel.h"
#include "PS2.h"
#include "printk.h"
#include "UART.h"
#include "x86.h"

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

static inline eflags_t get_eflags(void)
{
    eflags_t f;
    __asm__ volatile("pushfl\n\t"      // 1. push EFLAGS onto the stack
                     "popl %0"         // 2. pop into operand %0 (a register chosen by GCC)
                     : "=r"(f.value)); // 3. store that register into C variable f
    return f;
}
static inline void write_eflags(uint32_t f)
{
    __asm__ volatile("pushl %0\n\t" // 1. push the given value onto the stack
                     "popfl"        // 2. pop it into the CPU's EFLAGS register
                     :              // no outputs
                     : "r"(f));     // input: f goes into some register
}

int has_cpuid(void)
{
    eflags_t mask = {0};                     // empty eflag
    mask.ID = 1;                             // set id to 1
    eflags_t before = get_eflags();          // get all flags
    write_eflags(before.value ^ mask.value); // try to flip ID
    eflags_t after = get_eflags();           // get all flags
    write_eflags(before.value);              // restore flags
    return (before.ID != after.ID);          // changed? then CPUID exists
}

void cpuid(uint32_t leaf, uint32_t subleaf, generals_regs_t *out)
{
    uint32_t a;
    uint32_t b;
    uint32_t c;
    uint32_t d;
    __asm__ volatile("cpuid"
                     : "=a"(a), "=b"(b), "=c"(c), "=d"(d)
                     : "a"(leaf), "c"(subleaf));
    if (out)
    {
        out->eax = a;
        out->ebx = b;
        out->ecx = c;
        out->edx = d;
    }
}
