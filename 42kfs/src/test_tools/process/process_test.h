#pragma once

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief Run all process tests
 */
void test_processes(void);

/**
 * @brief Test process creation
 */
void test_process_creation(void);

/**
 * @brief Test process fork
 */
void test_process_fork(void);

/**
 * @brief Test process exit and wait
 */
void test_process_wait(void);

/**
 * @brief Test process signals
 */
void test_process_signals(void);

/**
 * @brief Test process memory (mmap)
 */
void test_process_memory(void);

/**
 * @brief Test exec_fn function
 */
void test_exec_fn(void);

/**
 * @brief Test multitasking/scheduling
 */
void test_multitasking(void);

/**
 * @brief Test scheduling order (round-robin)
 */
void test_scheduling_order(void);
