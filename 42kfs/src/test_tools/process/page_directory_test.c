#include "page_directory_test.h"
#include "../../process/process.h"
#include "../../memory/memory.h"
#include "../../lib/printk.h"
#include <stdbool.h>

/**
 * @brief Dummy function for test processes (should never be executed)
 */
static void dummy_process_func(void)
{
    while (true)
    {
        __asm__ volatile("hlt");
    }
}

/**
 * @brief Test that each process has its own page directory
 */
static bool test_process_has_page_directory(void)
{
    printk("\n=== Test 1: Process Page Directory Creation ===\n");

    // Create a process
    Process *p = process_create(dummy_process_func, "test_pd", 1000);
    if (p == NULL)
    {
        printk("  [FAIL] FAIL Failed to create process\n");
        return false;
    }

    // Check that page directory was created
    if (p->memory.page_dir == NULL)
    {
        printk("  [FAIL] FAIL Process has NULL page directory\n");
        return false;
    }

    printk("  Process PID %d has page directory at %p\n", p->pid, p->memory.page_dir);

    // Check that CR3 is set correctly
    if (p->context.cr3 != (uint32_t)p->memory.page_dir)
    {
        printk("  [FAIL] FAIL CR3 mismatch (CR3=%p, page_dir=%p)\n", (void *)p->context.cr3, p->memory.page_dir);
        return false;
    }

    printk("  [OK] OK Page directory created and CR3 set correctly\n");
    return true;
}

/**
 * @brief Test that different processes have different page directories
 */
static bool test_process_isolation(void)
{
    printk("\n=== Test 2: Process Page Directory Isolation ===\n");

    // Create two processes
    Process *p1 = process_create(dummy_process_func, "test_p1", 1000);
    Process *p2 = process_create(dummy_process_func, "test_p2", 1000);

    if (p1 == NULL || p2 == NULL)
    {
        printk("  [FAIL] FAIL Failed to create processes\n");
        return false;
    }

    // Check that they have different page directories
    if (p1->memory.page_dir == p2->memory.page_dir)
    {
        printk("  [FAIL] FAIL Processes share the same page directory\n");
        printk("    P1 page_dir: %p\n", p1->memory.page_dir);
        printk("    P2 page_dir: %p\n", p2->memory.page_dir);
        return false;
    }

    printk("  Process 1 page_dir: %p\n", p1->memory.page_dir);
    printk("  Process 2 page_dir: %p\n", p2->memory.page_dir);
    printk("  [OK] OK Processes have separate page directories\n");
    return true;
}

/**
 * @brief Test forked process page directory cloning
 */
static bool test_fork_page_directory(void)
{
    printk("\n=== Test 3: Fork Page Directory Cloning ===\n");

    // Create parent process
    Process *parent = process_create(dummy_process_func, "parent", 1000);
    if (parent == NULL)
    {
        printk("  [FAIL] FAIL Failed to create parent process\n");
        return false;
    }

    printk("  Parent page_dir: %p (CR3=%p)\n", parent->memory.page_dir, (void *)parent->context.cr3);

    // Fork the process
    Process *child = process_fork(parent);
    if (child == NULL)
    {
        printk("  [FAIL] FAIL Failed to fork process\n");
        return false;
    }

    printk("  Child page_dir: %p (CR3=%p)\n", child->memory.page_dir, (void *)child->context.cr3);

    // Check that child has different page directory
    if (child->memory.page_dir == parent->memory.page_dir)
    {
        printk("  [FAIL] FAIL Child shares parent's page directory\n");
        return false;
    }

    // Check that child's CR3 is set correctly
    if (child->context.cr3 != (uint32_t)child->memory.page_dir)
    {
        printk("  [FAIL] FAIL Child CR3 mismatch\n");
        return false;
    }

    printk("  [OK] OK Child has cloned page directory with correct CR3\n");
    return true;
}

/**
 * @brief Test that kernel mappings are preserved in process page directories
 */
static bool test_kernel_mappings(void)
{
    printk("\n=== Test 4: Kernel Space Mappings ===\n");

    Process *p = process_create(dummy_process_func, "test_kernel", 1000);
    if (p == NULL || p->memory.page_dir == NULL)
    {
        printk("  [FAIL] FAIL Failed to create process\n");
        return false;
    }

    PageDirectory *kernel_pd = get_kernel_page_directory();
    if (kernel_pd == NULL)
    {
        printk("  [FAIL] FAIL Failed to get kernel page directory\n");
        return false;
    }

    // Convert process page directory physical address to virtual
    PageDirectory *process_pd_virt = (PageDirectory *)phys_to_virt((uint32_t)p->memory.page_dir);

    // Check that kernel space entries (768-1023) are copied
    bool mappings_ok = true;
    uint32_t copied_entries = 0;

    for (uint32_t i = 768; i < 1024; i++)
    {
        if (kernel_pd->entries[i].value & PAGE_PRESENT)
        {
            if (process_pd_virt->entries[i].value != kernel_pd->entries[i].value)
            {
                printk("  [WARN] Entry %d mismatch\n", i);
                mappings_ok = false;
                break;
            }
            copied_entries++;
        }
    }

    if (mappings_ok && copied_entries > 0)
    {
        printk("  [OK] OK Kernel mappings preserved (%d entries)\n", copied_entries);
        return true;
    }
    else
    {
        printk("  [FAIL] FAIL Kernel mappings not properly copied\n");
        return false;
    }
}

/**
 * @brief Test virtual to physical address translation
 */
static bool test_virt_to_phys(void)
{
    printk("\n=== Test 5: Virtual to Physical Translation ===\n");

    Process *p = process_create(dummy_process_func, "test_virt", 1000);
    if (p == NULL || p->memory.page_dir == NULL)
    {
        printk("  [FAIL] FAIL Failed to create process\n");
        return false;
    }

    // Test translation of stack address
    uint32_t stack_virt = p->memory.stack_start;
    uint32_t stack_phys = virt_to_phys(p->memory.page_dir, stack_virt);

    if (stack_phys == 0)
    {
        printk("  [FAIL] FAIL Failed to translate stack address %p\n", (void *)stack_virt);
        return false;
    }

    printk("  Stack: virt=%p -> phys=%p [OK] OK\n", (void *)stack_virt, (void *)stack_phys);

    // Test translation of heap address
    uint32_t heap_virt = p->memory.heap_start;
    uint32_t heap_phys = virt_to_phys(p->memory.page_dir, heap_virt);

    if (heap_phys == 0)
    {
        printk("  [FAIL] FAIL Failed to translate heap address %p\n", (void *)heap_virt);
        return false;
    }

    printk("  Heap: virt=%p -> phys=%p [OK] OK\n", (void *)heap_virt, (void *)heap_phys);

    // Test unmapped address
    uint32_t unmapped_virt = 0x50000000;
    uint32_t unmapped_phys = virt_to_phys(p->memory.page_dir, unmapped_virt);

    if (unmapped_phys != 0)
    {
        printk("  [FAIL] FAIL Unmapped address translated to %p (should be 0)\n", (void *)unmapped_phys);
        return false;
    }

    printk("  Unmapped: virt=%p -> phys=0 [OK] OK\n", (void *)unmapped_virt);
    printk("  [OK] OK Address translation working correctly\n");
    return true;
}

/**
 * @brief Test process context switch and CR3 changes
 */
static bool test_context_switch_cr3(void)
{
    printk("\n=== Test 6: Context Switch CR3 Update ===\n");

    Process *p1 = process_create(dummy_process_func, "test_cs1", 1000);
    Process *p2 = process_create(dummy_process_func, "test_cs2", 1000);

    if (p1 == NULL || p2 == NULL)
    {
        printk("  [FAIL] FAIL Failed to create processes\n");
        return false;
    }

    printk("  Process 1: CR3=%p\n", (void *)p1->context.cr3);
    printk("  Process 2: CR3=%p\n", (void *)p2->context.cr3);

    // Verify that each process has a unique CR3
    if (p1->context.cr3 == p2->context.cr3)
    {
        printk("  [FAIL] FAIL Processes share the same CR3\n");
        return false;
    }
    printk("  [OK] OK Each process has unique CR3\n");

    // Verify CR3 points to valid page directory (physical address)
    if (p1->context.cr3 == 0 || p2->context.cr3 == 0)
    {
        printk("  [FAIL] FAIL Invalid CR3 (NULL)\n");
        return false;
    }

    // Verify CR3 is page-aligned (bottom 12 bits should be 0)
    if ((p1->context.cr3 & 0xFFF) != 0 || (p2->context.cr3 & 0xFFF) != 0)
    {
        printk("  [FAIL] FAIL CR3 not page-aligned\n");
        return false;
    }
    printk("  [OK] OK CR3 values are valid and page-aligned\n");

    // Verify CR3 matches page_dir
    if (p1->context.cr3 != (uint32_t)p1->memory.page_dir)
    {
        printk("  [FAIL] FAIL P1 CR3 mismatch with page_dir\n");
        return false;
    }
    if (p2->context.cr3 != (uint32_t)p2->memory.page_dir)
    {
        printk("  [FAIL] FAIL P2 CR3 mismatch with page_dir\n");
        return false;
    }
    printk("  [OK] OK CR3 matches page_dir for both processes\n");

    printk("  [OK] OK CR3 configuration is correct\n");
    return true;
}

/**
 * @brief Run all page directory tests
 */
void test_page_directories(void)
{
    printk("\n");
    printk("+----------------------------------------+\n");
    printk("|   Page Directory Test Suite            |\n");
    printk("+----------------------------------------+\n");

    uint32_t passed = 0;
    uint32_t total = 6;

    if (test_process_has_page_directory())
    {
        passed++;
    }
    if (test_process_isolation())
    {
        passed++;
    }
    if (test_fork_page_directory())
    {
        passed++;
    }
    if (test_kernel_mappings())
    {
        passed++;
    }
    if (test_virt_to_phys())
    {
        passed++;
    }
    if (test_context_switch_cr3())
    {
        passed++;
    }

    printk("\n");
    printk("+----------------------------------------+\n");
    if (passed == total)
    {
        printk("|   ALL PAGE DIRECTORY TESTS PASSED OK    |\n");
    }
    else
    {
        printk("|   SOME PAGE DIRECTORY TESTS FAILED FAIL   |\n");
    }
    printk("+----------------------------------------+\n");
    printk("\n");
    printk("Results: %d/%d tests passed\n\n", passed, total);
}
