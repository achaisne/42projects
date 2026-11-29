#pragma once

#include <stdint.h>

/**
 * @brief Run comprehensive exception handling tests
 *
 * Tests include:
 * - Division by zero (exception 0)
 * - Debug exception (exception 1)
 * - Breakpoint (exception 3)
 * - Overflow (exception 4)
 * - Bound range exceeded (exception 5)
 * - Invalid opcode (exception 6)
 * - Page fault (exception 14)
 * - General protection fault (exception 13)
 */
void test_exceptions(void);

/**
 * @brief Test division by zero exception
 */
void test_exception_divide_by_zero(void);

/**
 * @brief Test breakpoint exception
 */
void test_exception_breakpoint(void);

/**
 * @brief Test overflow exception
 */
void test_exception_overflow(void);

/**
 * @brief Test invalid opcode exception
 */
void test_exception_invalid_opcode(void);

/**
 * @brief Test general exception handling mechanism
 */
void test_exception_handlers(void);
