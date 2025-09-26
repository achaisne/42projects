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
        printk("[MEMTEST] kmalloc OK: %p, %p\n", kptr1, kptr2);
    }
    kfree(kptr1);
    kfree(kptr2);
    uint32_t ksz = ksize(kptr1);
    if (ksz != 0)
    {
        printk("[MEMTEST] ksize FAILED\n");
    }
    else
    {
        printk("[MEMTEST] ksize OK\n");
    }
    void *kbrk_ptr = kbrk(64);
    if (!kbrk_ptr)
    {
        printk("[MEMTEST] kbrk FAILED\n");
    }
    else
    {
        printk("[MEMTEST] kbrk OK: %p\n", kbrk_ptr);
    }

    // Test vmalloc/vfree/vsize/vbrk
    void *vptr1 = vmalloc(128);
    void *vptr2 = vmalloc(256);
    if (!vptr1 || !vptr2 || vptr1 == vptr2)
    {
        printk("[MEMTEST] vmalloc FAILED\n");
    }
    else
    {
        printk("[MEMTEST] vmalloc OK: %p, %p\n", vptr1, vptr2);
    }
    vfree(vptr1);
    vfree(vptr2);
    uint32_t vsz = vsize(vptr1);
    if (vsz != 0)
    {
        printk("[MEMTEST] vsize FAILED\n");
    }
    else
    {
        printk("[MEMTEST] vsize OK\n");
    }
    void *vbrk_ptr = vbrk(64);
    if (!vbrk_ptr)
    {
        printk("[MEMTEST] vbrk FAILED\n");
    }
    else
    {
        printk("[MEMTEST] vbrk OK: %p\n", vbrk_ptr);
    }

    // Test mapping/demapping
    uint32_t test_virt = 0xC0100000;
    uint32_t test_phys = alloc_phys_page();
    map_page(test_virt, test_phys, PAGE_RW);
    unmap_page(test_virt);
    free_phys_page(test_phys);
    printk("[MEMTEST] Mapping/unmapping test done\n");

    printk("[MEMTEST] All memory tests finished.\n");
}
