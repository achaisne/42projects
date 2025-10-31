#include "memory/memory.h"
#include "printk.h"
#include <stdbool.h>

/**
 * @brief Run all memory tests and print results
 */
void run_memory_tests(void)
{
    printk("[MEMTEST] Starting memory tests...\n");

    // Test alloc_phys_page/free_phys_page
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

    // Test kmalloc/kfree/ksize/kbrk
    void *kptr1 = kmalloc(128);
    void *kptr2 = kmalloc(256);
    if (!kptr1 || !kptr2 || kptr1 == kptr2)
    {
        printk("[MEMTEST] kmalloc FAILED\n");
    }
    else
    {
        printk("[MEMTEST] kmalloc OK: 0x%x, 0x%x\n", (uint32_t)kptr1, (uint32_t)kptr2);
    }

    // Test ksize before freeing
    uint32_t ksz1 = ksize(kptr1);
    uint32_t ksz2 = ksize(kptr2);
    if (ksz1 < 128 || ksz2 < 256)
    {
        printk("[MEMTEST] ksize FAILED (got %u and %u)\n", ksz1, ksz2);
    }
    else
    {
        printk("[MEMTEST] ksize OK (%u and %u)\n", ksz1, ksz2);
    }

    kfree(kptr1);
    kfree(kptr2);

    void *kbrk_ptr = kbrk(64);
    if (!kbrk_ptr)
    {
        printk("[MEMTEST] kbrk FAILED\n");
    }
    else
    {
        printk("[MEMTEST] kbrk OK: 0x%x\n", (uint32_t)kbrk_ptr);
    }

    // Test vmalloc/vfree/vsize/vbrk
    void *vptr1 = vmalloc(128);
    // Write to vptr1 to ensure it's usable and doesn't overlap with the next allocation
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
        // Skip vsize and vfree tests if vmalloc failed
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

    void *vbrk_ptr = vbrk(PAGE_SIZE);
    if (!vbrk_ptr)
    {
        printk("[MEMTEST] vbrk FAILED\n");
    }
    else
    {
        printk("[MEMTEST] vbrk OK: 0x%x\n", (uint32_t)vbrk_ptr);
    }

    // Test mapping/demapping
    // Use an address outside the kernel heap (0xC0100000-0xC0A00000)
    // to avoid unmapping a critical page
    uint32_t test_virt = 0xC0B00000; // 11 MB offset (just after initial 10 MB mapping)
    uint32_t test_phys = alloc_phys_page();
    map_page(test_virt, test_phys, PAGE_RW);
    unmap_page(test_virt);
    free_phys_page(test_phys);
    printk("[MEMTEST] Mapping/unmapping test done\n");

    printk("[MEMTEST] All memory tests finished.\n");
}
