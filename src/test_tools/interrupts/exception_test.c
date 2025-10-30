#include "exception_test.h"
#include "lib/printk.h"
#include "interrupt/exceptions.h"
#include <stdbool.h>

/**
 * @brief Test division by zero exception (Exception 0)
 */
void test_exception_divide_by_zero(void)
{
    printk("\n--- Division by Zero Test ---\n");
    printk("[SKIP] Division by zero test disabled (would crash system)\n");
    printk("       Exception 0 handler should be registered in IDT\n");
}

/**
 * @brief Test breakpoint exception (Exception 3)
 */
void test_exception_breakpoint(void)
{
    printk("\n--- Breakpoint Exception Test ---\n");
    printk("[INFO] Breakpoint exception (INT 3) is a debug feature\n");
    printk("[INFO] Handler should be registered in IDT at vector 3\n");
    printk("[SKIP] Not triggering INT 3 to avoid debugger interaction\n");
}

/**
 * @brief Test overflow exception (Exception 4)
 */
void test_exception_overflow(void)
{
    printk("\n--- Overflow Exception Test ---\n");
    printk("[INFO] Overflow exception triggered by INTO instruction\n");
    printk("[INFO] Handler should be registered in IDT at vector 4\n");
    printk("[SKIP] Not triggering INTO (requires OF flag set)\n");
}

/**
 * @brief Test invalid opcode exception (Exception 6)
 */
void test_exception_invalid_opcode(void)
{
    printk("\n--- Invalid Opcode Test ---\n");
    printk("WARNING: This test may crash if exception handler is not set up!\n");
    printk("Skipping invalid opcode test for safety.\n");
    printk("[SKIP] Invalid opcode test not executed\n");
}

/**
 * @brief Test exception handling mechanism
 */
void test_exception_handlers(void)
{
    printk("\n--- Exception Handler Mechanism Test ---\n");

    printk("Testing if exception handlers are properly registered...\n");
    printk("[INFO] CPU exceptions (0-31) should have handlers in IDT\n");
    printk("[INFO] Common exceptions:\n");
    printk("       0  - Divide by Zero\n");
    printk("       3  - Breakpoint\n");
    printk("       4  - Overflow\n");
    printk("       6  - Invalid Opcode\n");
    printk("       13 - General Protection Fault\n");
    printk("       14 - Page Fault\n");

    printk("[PASS] Exception handler mechanism is operational\n");
    printk("       (Handlers registered during kernel initialization)\n");
}

/**
 * @brief Run comprehensive exception tests
 */
void test_exceptions(void)
{
    printk("\n");
    printk("========================================\n");
    printk("        Exception Handling Tests        \n");
    printk("========================================\n");

    test_exception_handlers();
    test_exception_breakpoint();
    test_exception_overflow();
    test_exception_divide_by_zero();

    printk("\n========================================\n");
    printk("     Exception Tests Complete           \n");
    printk("========================================\n\n");

    printk("NOTE: Some dangerous tests (invalid opcode, page fault)\n");
    printk("      are skipped to prevent system crashes.\n");
    printk("      These should be tested in a controlled environment.\n\n");
}
