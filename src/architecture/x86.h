#pragma once

#include <stdint.h>
#include <stdarg.h>
#include <stdbool.h>

/**
 * EFLAGS register structure
 */
typedef union eflags_u
{
    uint32_t value; // raw 32-bit value
    struct
    {
        uint32_t CF : 1; // carry
        uint32_t : 1;
        uint32_t PF : 1; // parity
        uint32_t : 1;
        uint32_t AF : 1; // adjust
        uint32_t : 1;
        uint32_t ZF : 1;   // zero
        uint32_t SF : 1;   // sign
        uint32_t TF : 1;   // trap
        uint32_t IF : 1;   // interrupt enable
        uint32_t DF : 1;   // direction
        uint32_t OF : 1;   // overflow
        uint32_t IOPL : 2; // I/O privilege level
        uint32_t NT : 1;
        uint32_t : 1;
        uint32_t RF : 1;
        uint32_t VM : 1;
        uint32_t AC : 1;
        uint32_t VIF : 1;
        uint32_t VIP : 1;
        uint32_t ID : 1; // CPUID bit
        uint32_t : 10;   // reserved
    };
} eflags_t;

/**
 * Registers structure for CPUID instruction
 */
typedef struct generals_regs_s
{
    uint32_t eax;
    uint32_t ebx;
    uint32_t ecx;
    uint32_t edx;
} generals_regs_t;

/**
 * I/O port operations, read a byte from the given port
 */
uint8_t inb(uint16_t port);
/**
 * I/O port operations, write a byte to the given port
 */
void outb(uint16_t port, uint8_t val);

/**
 * I/O port operations, read a word from the given port
 */
uint16_t inw(uint16_t port);
/**
 * I/O port operations, write a word to the given port
 */
void outw(uint16_t port, uint16_t val);

/**
 * I/O port operations, read a double word from the given port
 */
uint32_t inl(uint16_t port);
/**
 * I/O port operations, write a double word to the given port
 */
void outl(uint16_t port, uint32_t val);

/**
 * Return 1 if CPUID instruction is supported
 */
bool has_cpuid(void);

/**
 * Execute CPUID with given leaf/subleaf
 */
void cpuid(uint32_t leaf, uint32_t subleaf, generals_regs_t *out);
