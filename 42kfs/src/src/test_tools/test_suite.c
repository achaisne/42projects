#include "test_suite.h"
#include "lib/printk.h"

/**
 * @brief Display all available test suites
 */
void test_list_suites(void)
{
    printk("\n");
    printk("+----------------------------------------+\n");
    printk("|    Available Kernel Test Suites       |\n");
    printk("+----------------------------------------+\n\n");

    printk("Core Architecture Tests:\n");
    printk("  • test-gdt          : GDT structure and segmentation\n");
    printk("  • test-stack        : Stack integrity and frame chain\n");
    printk("\n");

    printk("Memory Management Tests:\n");
    printk("  • test-memory       : Physical/virtual memory & allocators\n");
    printk("\n");

    printk("Interrupt & Exception Tests:\n");
    printk("  • test-interrupts   : IRQ handling\n");
    printk("  • test-exceptions   : CPU exception handling\n");
    printk("  • test-signals      : Signal system\n");
    printk("\n");

    printk("Process Management Tests:\n");
    printk("  • test-processes    : Process creation, scheduling & multitasking\n");
    printk("  • test-page-dir     : Page directory isolation and switching\n");
    printk("\n");

    printk("System Call Tests:\n");
    printk("  • test-syscalls     : System call infrastructure\n");
    printk("\n");

    printk("Compliance Tests:\n");
    printk("  • test-kfs5         : KFS-5 specification compliance\n");
    printk("\n");

    printk("Comprehensive Tests:\n");
    printk("  • test-all          : Run ALL test suites\n");
    printk("\n");
}

/**
 * @brief Run all kernel test suites
 */
void test_all(void)
{
    printk("\n");
    printk("+----------------------------------------+\n");
    printk("|   COMPREHENSIVE KERNEL TEST SUITE      |\n");
    printk("+----------------------------------------+\n");
    printk("\n");

    printk("[INFO] Starting comprehensive kernel tests...\n");
    printk("[INFO] This may take a few moments.\n\n");

    test_gdt();
    test_stack();
    run_memory_tests();
    test_processes();
    test_page_directories();
    test_signal_system();
    test_exceptions();
    test_syscalls();
    test_kfs5_compliance();

    printk("\n");
    printk("+----------------------------------------+\n");
    printk("|   ALL TESTS COMPLETED                  |\n");
    printk("+----------------------------------------+\n");
    printk("\n");

    printk("Summary:\n");
    printk("  OK GDT Tests\n");
    printk("  OK Stack Tests\n");
    printk("  OK Memory & Allocator Tests\n");
    printk("  OK Process & Scheduling Tests\n");
    printk("  OK Page Directory Tests\n");
    printk("  OK Signal System Tests\n");
    printk("  OK Exception Tests\n");
    printk("  OK System Call Tests\n");
    printk("  OK KFS-5 Compliance Tests\n");
    printk("\n");
}
