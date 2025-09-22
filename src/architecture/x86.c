
#include <stdbool.h>
#include "kernel.h"
#include "PS2.h"
#include "printk.h"
#include "UART.h"
#include "x86.h"

/**
 * Read a byte (uint8_t) from the given I/O port
 */
uint8_t inb(uint16_t port)
{
    uint8_t ret;

    __asm__ volatile("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

/**
 * Write a byte (uint8_t) to the given I/O port
 */
void outb(uint16_t port, uint8_t val)
{
    __asm__ volatile("outb %0, %1" : : "a"(val), "Nd"(port));
}

/**
 * Read a word (uint16_t) from the given I/O port
 */
uint16_t inw(uint16_t port)
{
    uint16_t ret;

    __asm__ volatile("inw %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

/**
 * Write a word (uint16_t) to the given I/O port
 */
void outw(uint16_t port, uint16_t val)
{
    __asm__ volatile("outw %0, %1" : : "a"(val), "Nd"(port));
}

/**
 * Read a double word (uint32_t) from the given I/O port
 */
uint32_t inl(uint16_t port)
{
    uint32_t ret;

    __asm__ volatile("inl %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

/**
 * Write a double word (uint32_t) to the given I/O port
 */
void outl(uint16_t port, uint32_t val)
{
    __asm__ volatile("outl %0, %1" : : "a"(val), "Nd"(port));
}

/**
 * Get the current value of the EFLAGS register
 */
static inline eflags_t get_eflags(void)
{
    eflags_t f;
    __asm__ volatile("pushfl\n\t"      // 1. push EFLAGS onto the stack
                     "popl %0"         // 2. pop into operand %0 (a register chosen by GCC)
                     : "=r"(f.value)); // 3. store that register into C variable f
    return f;
}

/**
 * Set the EFLAGS register to the given value
 */
static inline void write_eflags(uint32_t f)
{
    __asm__ volatile("pushl %0\n\t" // 1. push the given value onto the stack
                     "popfl"        // 2. pop it into the CPU's EFLAGS register
                     :              // no outputs
                     : "r"(f));     // input: f goes into some register
}
/**
 * Return 1 if CPUID instruction is supported
 */
bool has_cpuid(void)
{
    eflags_t mask = {0};                     // empty eflag
    mask.ID = 1;                             // set id to 1
    eflags_t before = get_eflags();          // get all flags
    write_eflags(before.value ^ mask.value); // try to flip ID
    eflags_t after = get_eflags();           // get all flags
    write_eflags(before.value);              // restore flags
    return (before.ID != after.ID);          // changed? then CPUID exists
}

/**
 * Execute the CPUID instruction with the given leaf and subleaf,
 * and store the results in the given generals_regs_t structure.
 * If out is NULL, do nothing.
 */
void cpuid(uint32_t leaf, uint32_t subleaf, generals_regs_t *out)
{
    uint32_t a;
    uint32_t b;
    uint32_t c;
    uint32_t d;

    if (!out)
        return;

    __asm__ volatile("cpuid"
                     : "=a"(a), "=b"(b), "=c"(c), "=d"(d)
                     : "a"(leaf), "c"(subleaf));

    out->eax = a;
    out->ebx = b;
    out->ecx = c;
    out->edx = d;
}
