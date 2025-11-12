#pragma once

/**
 * @brief Master test suite header
 *
 * This file provides access to all test suites available in the kernel.
 * Tests can be invoked individually or all at once.
 */

#include "gdt/gdt_test.h"
#include "stack/stack_test.h"
#include "memory/memory_test.h"
#include "memory/memory_allocator_test.h"
#include "interrupts/interrupt_test.h"
#include "interrupts/exception_test.h"
#include "process/process_test.h"
#include "process/page_directory_test.h"
#include "process/multitasking_test.h"
#include "syscalls/syscall_test.h"

/**
 * @brief Run all available kernel tests
 *
 * This function executes all test suites in sequence.
 * Use with caution as some tests may be invasive.
 */
void test_all(void);

/**
 * @brief Display available test suites
 */
void test_list_suites(void);
