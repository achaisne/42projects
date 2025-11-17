#include "memory/memory.h"
#include "printk.h"
#include <stdbool.h>

/**
 * @brief Test basic kmalloc/kfree functionality
 */
static void test_kmalloc_basic(void)
{
    printk("[TEST] kmalloc basic allocation...\n");

    void *ptr1 = kmalloc(32);
    if (ptr1 == NULL)
    {
        printk("[FAIL] kmalloc(32) returned NULL\n");
        return;
    }
    printk("[PASS] kmalloc(32) = %p\n", ptr1);

    uint32_t size1 = ksize(ptr1);
    if (size1 < 32)
    {
        printk("[FAIL] ksize returned %u, expected >= 32\n", size1);
        return;
    }
    printk("[PASS] ksize(%p) = %u\n", ptr1, size1);

    kfree(ptr1);
    printk("[PASS] kfree(%p) succeeded\n", ptr1);
}

/**
 * @brief Test multiple allocations
 */
static void test_kmalloc_multiple(void)
{
    printk("[TEST] kmalloc multiple allocations...\n");

    void *ptr1 = kmalloc(16);
    void *ptr2 = kmalloc(32);
    void *ptr3 = kmalloc(64);

    if (ptr1 == NULL || ptr2 == NULL || ptr3 == NULL)
    {
        printk("[FAIL] One of the allocations failed\n");
        return;
    }

    printk("[PASS] Allocated 3 blocks: %p, %p, %p\n", ptr1, ptr2, ptr3);

    if (ksize(ptr1) < 16 || ksize(ptr2) < 32 || ksize(ptr3) < 64)
    {
        printk("[FAIL] Size verification failed\n");
        return;
    }

    printk("[PASS] Sizes: %u, %u, %u\n", ksize(ptr1), ksize(ptr2), ksize(ptr3));

    kfree(ptr2);
    kfree(ptr1);
    kfree(ptr3);

    printk("[PASS] All blocks freed successfully\n");
}

/**
 * @brief Test allocation and reuse (fragmentation/merging)
 */
static void test_kmalloc_reuse(void)
{
    printk("[TEST] kmalloc free and reuse...\n");

    void *ptr1 = kmalloc(64);
    void *ptr2 = kmalloc(64);
    void *ptr3 = kmalloc(64);

    printk("[INFO] Allocated 3 x 64 bytes: %p, %p, %p\n", ptr1, ptr2, ptr3);

    kfree(ptr2);
    printk("[INFO] Freed middle block %p\n", ptr2);

    void *ptr4 = kmalloc(32);
    printk("[INFO] Allocated 32 bytes: %p\n", ptr4);

    if (ptr4 == ptr2)
    {
        printk("[PASS] Memory reused correctly (same address)\n");
    }
    else if (ptr4 > ptr1 && ptr4 < ptr3)
    {
        printk("[PASS] Memory reused correctly (in freed space)\n");
    }
    else
    {
        printk("[INFO] New allocation at different location (acceptable)\n");
    }

    kfree(ptr1);
    kfree(ptr3);
    kfree(ptr4);

    printk("[PASS] Free and reuse test completed\n");
}

/**
 * @brief Test vmalloc/vfree functionality
 */
static void test_vmalloc_basic(void)
{
    printk("[TEST] vmalloc basic allocation...\n");

    void *ptr1 = vmalloc(PAGE_SIZE);
    if (ptr1 == NULL)
    {
        printk("[FAIL] vmalloc(%u) returned NULL\n", PAGE_SIZE);
        return;
    }
    printk("[PASS] vmalloc(%u) = %p\n", PAGE_SIZE, ptr1);

    uint32_t size1 = vsize(ptr1);
    if (size1 < PAGE_SIZE)
    {
        printk("[FAIL] vsize returned %u, expected >= %u\n", size1, PAGE_SIZE);
        return;
    }
    printk("[PASS] vsize(%p) = %u\n", ptr1, size1);

    vfree(ptr1);
    printk("[PASS] vfree(%p) succeeded\n", ptr1);
}

/**
 * @brief Test edge cases
 */
static void test_edge_cases(void)
{
    printk("[TEST] Edge cases...\n");

    kfree(NULL);
    vfree(NULL);
    printk("[PASS] free(NULL) handled correctly\n");

    uint32_t size_null = ksize(NULL);
    if (size_null == 0)
    {
        printk("[PASS] ksize(NULL) = 0\n");
    }

    void *ptr_zero = kmalloc(0);
    if (ptr_zero == NULL)
    {
        printk("[PASS] kmalloc(0) returns NULL\n");
    }
    else
    {
        printk("[INFO] kmalloc(0) = %p (implementation-specific)\n", ptr_zero);
        kfree(ptr_zero);
    }
}

/**
 * @brief Run all memory tests and print results
 */
void run_memory_tests(void)
{
    // Reset allocators to ensure clean state for testing
    // This prevents state pollution from previous test runs
    memory_allocator_reset();

    printk("\n");
    printk("+----------------------------------------+\n");
    printk("|   MEMORY & ALLOCATOR TEST SUITE        |\n");
    printk("+----------------------------------------+\n");
    printk("\n");

    // Allocator tests
    test_kmalloc_basic();
    printk("\n");

    test_kmalloc_multiple();
    printk("\n");

    test_kmalloc_reuse();
    printk("\n");

    test_vmalloc_basic();
    printk("\n");

    test_edge_cases();
    printk("\n");

    // Physical memory tests
    printk("[MEMTEST] Starting physical memory tests...\n");

    uint32_t phys1 = alloc_phys_page();
    uint32_t phys2 = alloc_phys_page();
    if (phys1 == 0 || phys2 == 0 || phys1 == phys2)
    {
        printk("[MEMTEST] Physical page allocation FAILED\n");
    }
    else
    {
        printk("[MEMTEST] Physical page allocation OK: %x, %x\n", phys1, phys2);
    }
    free_phys_page(phys1);
    free_phys_page(phys2);
    uint32_t phys3 = alloc_phys_page();
    if (phys3 != phys1)
    {
        printk("[MEMTEST] Physical page free/reuse FAILED\n");
    }
    else
    {
        printk("[MEMTEST] Physical page free/reuse OK\n");
    }
    free_phys_page(phys3);

    // Virtual memory operations
    void *vptr1 = vmalloc(128);
    if (vptr1)
    {
        *((uint32_t *)vptr1) = 0xDEADBEEF;
    }
    void *vptr2 = vmalloc(256);
    if (!vptr1 || !vptr2 || vptr1 == vptr2)
    {
        printk("[MEMTEST] vmalloc FAILED (vptr1=0x%x, vptr2=0x%x)\n", (uint32_t)vptr1, (uint32_t)vptr2);
        if (vptr1)
        {
            uint32_t check = *((uint32_t *)vptr1);
            printk("[MEMTEST] vptr1 content after vptr2 alloc: 0x%x (expected 0xDEADBEEF)\n", check);
        }
    }
    else
    {
        printk("[MEMTEST] vmalloc OK: 0x%x, 0x%x\n", (uint32_t)vptr1, (uint32_t)vptr2);

        uint32_t vsz1 = vsize(vptr1);
        uint32_t vsz2 = vsize(vptr2);
        if (vsz1 >= 128 && vsz2 >= 256)
        {
            printk("[MEMTEST] vsize OK (%u and %u)\n", vsz1, vsz2);
        }
        else
        {
            printk("[MEMTEST] vsize FAILED (got %u and %u)\n", vsz1, vsz2);
        }

        vfree(vptr1);
        vfree(vptr2);
    }

    // Note: vbrk permanently advances the heap, so we skip it to avoid state pollution
    // across multiple test runs. vbrk is designed for permanent allocations only.

    // Test mapping/unmapping
    uint32_t test_virt = 0xC0B00000;
    uint32_t test_phys = alloc_phys_page();
    if (test_phys != 0)
    {
        map_page(test_virt, test_phys, PAGE_RW);
        unmap_page(test_virt);
        free_phys_page(test_phys);
        printk("[MEMTEST] Mapping/unmapping test done\n");
    }
    else
    {
        printk("[MEMTEST] Mapping/unmapping test SKIPPED (no physical pages)\n");
    }

    printk("\n");
    printk("+----------------------------------------+\n");
    printk("|   MEMORY TESTS COMPLETED               |\n");
    printk("+----------------------------------------+\n");
    printk("\n");
}
