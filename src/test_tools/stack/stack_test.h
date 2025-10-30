#pragma once

#include <stdint.h>

/**
 * @brief Run comprehensive stack tests
 *
 * Tests include:
 * - Stack alignment verification
 * - Stack growth direction
 * - Stack bounds checking
 * - Frame pointer chain validation
 * - Stack overflow detection capabilities
 */
void test_stack(void);

/**
 * @brief Test stack alignment
 */
void test_stack_alignment(void);

/**
 * @brief Test stack growth and direction
 */
void test_stack_growth(void);

/**
 * @brief Test frame pointer chain
 */
void test_stack_frame_chain(void);

/**
 * @brief Test stack bounds and limits
 */
void test_stack_bounds(void);

/**
 * @brief Dump current stack content (for debugging)
 */
void test_stack_dump(void);
