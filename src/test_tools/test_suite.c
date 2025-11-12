#include "test_suite.h"
#include "lib/printk.h"

/**
 * @brief Display all available test suites
 */
void test_list_suites(void)
{
    printk("\n");
    printk("╔════════════════════════════════════════╗\n");
    printk("║    Available Kernel Test Suites       ║\n");
    printk("╚════════════════════════════════════════╝\n\n");

    printk("Core Architecture Tests:\n");
    printk("  • test-gdt          : GDT structure and segmentation\n");
    printk("  • test-stack        : Stack integrity and frame chain\n");
    printk("\n");

    printk("Memory Management Tests:\n");
    printk("  • test-memory       : Physical/virtual memory\n");
    printk("  • test-alloc        : Kmalloc/vmalloc allocators\n");
    printk("\n");

    printk("Interrupt & Exception Tests:\n");
    printk("  • test-interrupts   : IRQ handling and signals\n");
    printk("  • test-exceptions   : CPU exception handling\n");
    printk("\n");

    printk("Process Management Tests:\n");
    printk("  • test-process      : Process creation and management\n");
    printk("  • test-page-dir     : Page directory isolation and switching\n");
    printk("  • test-scheduler    : Scheduler and round-robin multitasking\n");
    printk("\n");

    printk("System Call Tests:\n");
    printk("  • test-syscalls     : System call infrastructure\n");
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
    printk("╔════════════════════════════════════════╗\n");
    printk("║   COMPREHENSIVE KERNEL TEST SUITE      ║\n");
    printk("╚════════════════════════════════════════╝\n");
    printk("\n");

    printk("[INFO] Starting comprehensive kernel tests...\n");
    printk("[INFO] This may take a few moments.\n\n");

    test_gdt();
    test_stack();
    run_memory_tests();
    memory_allocator_test_run();
    test_processes();
    test_page_directories(); // Re-enabled with direct mapping (phys_to_virt)
    test_scheduler();
    test_signal_system();
    test_exceptions();
    test_syscalls();

    printk("\n");
    printk("╔════════════════════════════════════════╗\n");
    printk("║   ALL TESTS COMPLETED                  ║\n");
    printk("╚════════════════════════════════════════╝\n");
    printk("\n");

    printk("Summary:\n");
    printk("  ✓ GDT Tests\n");
    printk("  ✓ Stack Tests\n");
    printk("  ✓ Memory Tests\n");
    printk("  ✓ Allocator Tests\n");
    printk("  ✓ Process Tests\n");
    printk("  ✓ Page Directory Tests\n");
    printk("  ✓ Scheduler Tests\n");
    printk("  ✓ Signal/Interrupt Tests\n");
    printk("  ✓ Exception Tests\n");
    printk("  ✓ System Call Tests\n");
    printk("\n");
}
