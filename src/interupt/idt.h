#pragma once

#include <stdint.h>


/**
 * @brief Interrupt frame structure passed to handlers
 */
typedef struct interrupt_frame_s {
    uint32_t int_no;   ///< Interrupt vector number
    uint32_t err_code; ///< Error code (0 if not available)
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
