#pragma once

#include <stdint.h>
#include "idt.h"

/**
 * @brief Handler for exception #0: Divide by Zero
 * @param frame Interrupt frame containing register state
 */
void exception_divide_by_zero(interrupt_frame_t *frame);

/**
 * @brief Handler for exception #13: General Protection Fault
 * @param frame Interrupt frame containing register state
 */
void exception_general_protection_fault(interrupt_frame_t *frame);

/**
 * @brief Handler for exception #14: Page Fault
 * @param frame Interrupt frame containing register state
 */
void exception_page_fault(interrupt_frame_t *frame);

/**
 * @brief Initialize exception handlers
 * @note Should be called during interrupt system initialization
 */
void init_exceptions(void);
