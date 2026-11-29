#pragma once

#include <stdint.h>

/**
 * @brief Interrupt frame structure passed to handlers
 * @note This structure MUST match the stack layout created by trapasm.s
 *       ESP points to the last pushed value (GS), struct accesses from that address upward
 */
typedef struct interrupt_frame_s
{
    // Saved segment registers (pushed by alltraps) - LAST pushed = at ESP
    uint32_t gs;
    uint32_t fs;
    uint32_t es;
    uint32_t ds;
    // General purpose registers (pushed by pusha)
    uint32_t edi;
    uint32_t esi;
    uint32_t ebp;
    uint32_t esp_dummy; ///< ESP value before pusha (not the actual ESP)
    uint32_t ebx;
    uint32_t edx;
    uint32_t ecx;
    uint32_t eax;
    // Pushed by vector stub
    uint32_t int_no;   ///< Interrupt vector number
    uint32_t err_code; ///< Error code (0 if not available)
    // Pushed by CPU on interrupt - FIRST pushed
    uint32_t eip;
    uint32_t cs;
    uint32_t eflags;
    uint32_t esp;
    uint32_t ss;
} interrupt_frame_t;

/**
 * @brief Interrupt handler function pointer type
 */
typedef void (*interrupt_handler_t)(interrupt_frame_t *frame);

/**
 * @brief Initialize the Interrupt Descriptor Table (IDT)
 */
void init_idt();

/**
 * @brief Set an interrupt handler for a specific vector
 * @param vector Interrupt vector number
 * @param handler Function pointer to handler
 */
void set_idt_handler(uint8_t vector, interrupt_handler_t handler);
