#pragma once

#include <stdint.h>
#include "idt.h"

/**
 * @brief Handler for exception #0: Divide by Zero
 * @param frame Interrupt frame containing register state
 */
void exception_divide_by_zero(interrupt_frame_t *frame);

/**
 * @brief Handler for exception #1: Debug
 * @param frame Interrupt frame containing register state
 */
void exception_debug(interrupt_frame_t *frame);

/**
 * @brief Handler for exception #2: Non-Maskable Interrupt
 * @param frame Interrupt frame containing register state
 */
void exception_nmi(interrupt_frame_t *frame);

/**
 * @brief Handler for exception #3: Breakpoint
 * @param frame Interrupt frame containing register state
 */
void exception_breakpoint(interrupt_frame_t *frame);

/**
 * @brief Handler for exception #4: Overflow
 * @param frame Interrupt frame containing register state
 */
void exception_overflow(interrupt_frame_t *frame);

/**
 * @brief Handler for exception #5: Bound Range Exceeded
 * @param frame Interrupt frame containing register state
 */
void exception_bound_range(interrupt_frame_t *frame);

/**
 * @brief Handler for exception #6: Invalid Opcode
 * @param frame Interrupt frame containing register state
 */
void exception_invalid_opcode(interrupt_frame_t *frame);

/**
 * @brief Handler for exception #7: Coprocessor Not Available
 * @param frame Interrupt frame containing register state
 */
void exception_device_not_available(interrupt_frame_t *frame);

/**
 * @brief Handler for exception #8: Double Fault
 * @param frame Interrupt frame containing register state
 */
void exception_double_fault(interrupt_frame_t *frame);

/**
 * @brief Handler for exception #9: Coprocessor Segment Overrun
 * @param frame Interrupt frame containing register state
 */
void exception_coprocessor_segment_overrun(interrupt_frame_t *frame);

/**
 * @brief Handler for exception #10: Invalid TSS
 * @param frame Interrupt frame containing register state
 */
void exception_invalid_tss(interrupt_frame_t *frame);

/**
 * @brief Handler for exception #11: Segment Not Present
 * @param frame Interrupt frame containing register state
 */
void exception_segment_not_present(interrupt_frame_t *frame);

/**
 * @brief Handler for exception #12: Stack Fault
 * @param frame Interrupt frame containing register state
 */
void exception_stack_fault(interrupt_frame_t *frame);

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
 * @brief Handler for exception #16: x87 FPU Floating-Point Error
 * @param frame Interrupt frame containing register state
 */
void exception_fpu_error(interrupt_frame_t *frame);

/**
 * @brief Handler for exception #17: Alignment Check
 * @param frame Interrupt frame containing register state
 */
void exception_alignment_check(interrupt_frame_t *frame);

/**
 * @brief Handler for exception #18: Machine Check
 * @param frame Interrupt frame containing register state
 */
void exception_machine_check(interrupt_frame_t *frame);

/**
 * @brief Handler for exception #19: SIMD Floating-Point Exception
 * @param frame Interrupt frame containing register state
 */
void exception_simd_fp(interrupt_frame_t *frame);

/**
 * @brief Initialize exception handlers
 * @note Should be called during interrupt system initialization
 */
void init_exceptions(void);
