#pragma once

#include <stdint.h>

/**
 * @brief Test signal system functionality
 */
void test_signal_system(void);

/**
 * @brief Test keyboard layout switching
 */
void test_keyboard_layout(void);

/**
 * @brief Test I/O functions (getchar, putchar, get_line)
 */
void test_io_functions(void);

/**
 * @brief Test stack trace and register save functionality
 */
void test_panic_features(void);

/**
 * @brief Run all interrupt/signal/IO tests
 */
void run_all_interrupt_tests(void);
