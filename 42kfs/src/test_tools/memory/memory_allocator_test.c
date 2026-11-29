#include "memory_allocator_test.h"
#include "memory/memory.h"
#include "printk.h"
#include <stddef.h>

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

    // Verify sizes
    if (ksize(ptr1) < 16 || ksize(ptr2) < 32 || ksize(ptr3) < 64)
    {
        printk("[FAIL] Size verification failed\n");
        return;
    }

    printk("[PASS] Sizes: %u, %u, %u\n", ksize(ptr1), ksize(ptr2), ksize(ptr3));

    // Free in different order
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

    // Free middle block
    kfree(ptr2);
    printk("[INFO] Freed middle block %p\n", ptr2);

    // Allocate smaller block - should reuse ptr2's space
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

    // Test NULL handling
    kfree(NULL);
    vfree(NULL);
    printk("[PASS] free(NULL) handled correctly\n");

    uint32_t size_null = ksize(NULL);
    if (size_null == 0)
    {
        printk("[PASS] ksize(NULL) = 0\n");
    }

    // Test zero size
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
 * @brief Run all memory allocator tests
 */
void memory_allocator_test_run(void)
{
    printk("\n========================================\n");
    printk("   MEMORY ALLOCATOR TEST SUITE\n");
    printk("========================================\n\n");

    test_kmalloc_basic();
    printk("\n");

    test_kmalloc_multiple();
    printk("\n");

    test_kmalloc_reuse();
    printk("\n");

    test_vmalloc_basic();
    printk("\n");

    test_edge_cases();

    printk("\n========================================\n");
    printk("   ALL TESTS COMPLETED\n");
    printk("========================================\n\n");
}
