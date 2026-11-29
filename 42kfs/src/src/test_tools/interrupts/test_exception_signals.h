#pragma once

/**
 * @brief Run exception-to-signal integration tests
 *
 * Tests that exceptions properly send signals to processes:
 * - Divide by zero -> SIGFPE
 * - Invalid opcode -> SIGILL
 * - Page fault -> SIGSEGV
 * - General Protection Fault -> SIGSEGV
 * - Breakpoint -> SIGTRAP
 */
void test_exception_signals(void);
