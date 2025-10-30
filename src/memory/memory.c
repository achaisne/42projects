#include "memory/memory.h"
#include <stdint.h>
#include "kernel.h"
#include "libc.h"
#include "printk.h"

// Macros locales
#define MAX_PHYS_MEM (10 * 1024 * 1024) // 10 MB max
#define PHYS_PAGES (MAX_PHYS_MEM / PAGE_SIZE)

// Variables globales statiques
/**
 * @brief Start address of the kernel heap (after initial mapping)
 */
static uint32_t kernel_heap_start = KERNEL_SPACE_START + (1 << 20);        // After initial mapping
static uint32_t kernel_heap_end = KERNEL_SPACE_START + (10 * 1024 * 1024); // 10 MB limit
static uint32_t kernel_heap_brk = 0;
static uint32_t vmalloc_brk = 0;
static PageDirectory kernel_page_directory __attribute__((aligned(PAGE_SIZE)));
static PageTable kernel_page_tables[PAGE_ENTRIES] __attribute__((aligned(PAGE_SIZE)));
static uint8_t phys_bitmap[PHYS_PAGES / 8] = {0};

// Prototypes statiques
/**
 * @brief Find and allocate a free physical memory page.
 * @return Physical address of the allocated page, or 0 if none available.
 */
static uint32_t find_free_phys_page(void);
/**
 * @brief Release a previously allocated physical memory page.
 * @param addr Physical address to release.
 */
static void release_phys_page(uint32_t addr);

/**
 * @brief Allocate memory in kernel space (bump allocator)
 * @param size Size in bytes
 * @return Pointer to allocated memory or NULL
 */
void *kmalloc(uint32_t size)
{
    if (kernel_heap_brk == 0)
        kernel_heap_brk = kernel_heap_start;
    size = ALIGN_UP(size, 8);
    if (kernel_heap_brk + size > kernel_heap_end)
        return NULL;
    void *ptr = (void *)kernel_heap_brk;
    kernel_heap_brk += size;
    return ptr;
}

/**
 * @brief Free memory allocated by kmalloc
 * @warning This is a bump allocator: individual deallocation is NOT supported.
 *          This function exists for API compatibility but does nothing.
 *          Memory is only reclaimed when the kernel is restarted.
 * @param ptr Pointer to free (ignored)
 */
void kfree(void *ptr)
{
    // Bump allocator: no real free
    (void)ptr;
}

/**
 * @brief Get size of allocated memory
 * @warning Not supported in bump allocator implementation
 * @param ptr Pointer to allocated memory
 * @return Always returns 0 (not supported)
 */
uint32_t ksize(void *ptr)
{
    // Not supported in bump allocator
    (void)ptr;
    return 0;
}

/**
 * @brief Increment kernel heap break point
 * @param increment Number of bytes to increment
 * @return Pointer to the start of the newly allocated region, or NULL on failure
 * @note Similar to Unix sbrk(): returns the OLD break value before increment
 */
void *kbrk(uint32_t increment)
{
    if (kernel_heap_brk == 0)
    {
        kernel_heap_brk = kernel_heap_start;
    }
    if (kernel_heap_brk + increment > kernel_heap_end)
    {
        return NULL;
    }
    void *old_brk = (void *)kernel_heap_brk;
    kernel_heap_brk += increment;
    return old_brk;
}

/**
 * @brief Allocate virtually contiguous kernel memory (physically non-contiguous)
 * @param size Size in bytes (will be rounded up to page size)
 * @return Virtual address or NULL on failure
 * @note Physical pages are allocated on-demand and may be scattered in RAM.
 */
void *vmalloc(uint32_t size)
{
    if (vmalloc_brk == 0)
    {
        vmalloc_brk = VMALLOC_START;
    }

    size = ALIGN_UP(size, PAGE_SIZE);

    if (vmalloc_brk + size > VMALLOC_END)
    {
        return NULL;
    }

    uint32_t virt_start = vmalloc_brk;

    // Map each page to a potentially non-contiguous physical page
    for (uint32_t offset = 0; offset < size; offset += PAGE_SIZE)
    {
        uint32_t phys = alloc_phys_page();
        if (phys == 0)
        {
            // TODO: Rollback mappings on failure
            return NULL;
        }
        map_page(virt_start + offset, phys, PAGE_RW);
    }

    vmalloc_brk += size;
    return (void *)virt_start;
}

/**
 * @brief Free memory allocated by vmalloc
 * @warning This is a bump allocator: individual deallocation is NOT supported.
 *          This function exists for API compatibility but does nothing.
 * @param ptr Pointer to free (ignored)
 */
void vfree(void *ptr)
{
    // Bump allocator: no real free
    (void)ptr;
}

/**
 * @brief Get size of vmalloc'd memory
 * @warning Not supported in bump allocator implementation
 * @param ptr Pointer to allocated memory
 * @return Always returns 0 (not supported)
 */
uint32_t vsize(void *ptr)
{
    // Not supported in bump allocator
    (void)ptr;
    return 0;
}

/**
 * @brief Increment vmalloc break point
 * @param increment Number of bytes to increment (will be rounded up to page size)
 * @return Pointer to the start of the newly allocated region, or NULL on failure
 * @note Similar to Unix sbrk(): returns the OLD break value before increment
 */
void *vbrk(uint32_t increment)
{
    if (vmalloc_brk == 0)
    {
        vmalloc_brk = VMALLOC_START;
    }

    increment = ALIGN_UP(increment, PAGE_SIZE);

    if (vmalloc_brk + increment > VMALLOC_END)
    {
        return NULL;
    }

    uint32_t virt_start = vmalloc_brk;

    // Map each page to a potentially non-contiguous physical page
    for (uint32_t offset = 0; offset < increment; offset += PAGE_SIZE)
    {
        uint32_t phys = alloc_phys_page();
        if (phys == 0)
        {
            // TODO: Rollback mappings on failure
            return NULL;
        }
        map_page(virt_start + offset, phys, PAGE_RW);
    }

    void *old_brk = (void *)vmalloc_brk;
    vmalloc_brk += increment;
    return old_brk;
}

/**
 * @brief Find and allocate a free physical memory page.
 * @return Physical address of the allocated page, or 0 if none available.
 */
static uint32_t find_free_phys_page(void)
{
    for (uint32_t i = 0; i < PHYS_PAGES; ++i)
    {
        uint32_t byte = i / 8;
        uint8_t bit = 1 << (i % 8);
        if (!(phys_bitmap[byte] & bit))
        {
            phys_bitmap[byte] |= bit;
            return i * PAGE_SIZE;
        }
    }
    return 0; // No more free pages
}

/**
 * @brief Release a previously allocated physical memory page.
 * @param addr Physical address to release.
 */
static void release_phys_page(uint32_t addr)
{
    uint32_t i = addr / PAGE_SIZE;
    uint32_t byte = i / 8;
    uint8_t bit = 1 << (i % 8);
    phys_bitmap[byte] &= ~bit;
}

/**
 * @brief Initialize memory paging and kernel space
 */
void memory_init(void)
{
    // Initialize page directory and tables to zero
    for (uint32_t i = 0; i < PAGE_ENTRIES; ++i)
    {
        kernel_page_directory.entries[i].value = 0;
        for (uint32_t j = 0; j < PAGE_ENTRIES; ++j)
        {
            kernel_page_tables[i].entries[j].value = 0;
        }
    }

    // Initialize physical bitmap
    for (uint32_t i = 0; i < sizeof(phys_bitmap); ++i)
    {
        phys_bitmap[i] = 0;
    }

    // Reserve first 256 pages (1 MB: BIOS, VGA, kernel code/data)
    for (uint32_t i = 0; i < 256; ++i)
    {
        uint32_t byte = i / 8;
        uint8_t bit = 1 << (i % 8);
        phys_bitmap[byte] |= bit;
    }

    // Identity map first 10 MB (0x0 -> 0x0)
    // This is needed so the code continues to work immediately after enabling paging
    for (uint32_t addr = 0; addr < (10 * 1024 * 1024); addr += PAGE_SIZE)
    {
        map_page(addr, addr, PAGE_RW);
    }

    // Higher-half map kernel space (0xC0000000 -> 0x0)
    // Map 10 MB starting at KERNEL_SPACE_START to physical 0x0
    for (uint32_t offset = 0; offset < (10 * 1024 * 1024); offset += PAGE_SIZE)
    {
        map_page(KERNEL_SPACE_START + offset, offset, PAGE_RW);
    }

    // Enable paging
    asm volatile("mov %0, %%cr3" : : "r"(&kernel_page_directory));
    uint32_t cr0;
    asm volatile("mov %%cr0, %0" : "=r"(cr0));
    cr0 |= 0x80000001;
    asm volatile("mov %0, %%cr0" : : "r"(cr0));

    printk("[MEMORY] Paging enabled: identity (0x0->0x0) + higher-half (0xC0000000->0x0)\n");
}

/**
 * @brief Allocate a physical memory page
 * @return Physical address of the allocated page
 */
uint32_t alloc_phys_page(void)
{
    return find_free_phys_page();
}

/**
 * @brief Free a physical memory page
 * @param addr Physical address to free
 */
void free_phys_page(uint32_t addr)
{
    release_phys_page(addr);
}

/**
 * @brief Map a virtual page to a physical page
 * @param virt_addr Virtual address
 * @param phys_addr Physical address
 * @param flags Access flags
 */
void map_page(uint32_t virt_addr, uint32_t phys_addr, uint32_t flags)
{
    uint32_t pd_idx = virt_addr >> 22;
    uint32_t pt_idx = (virt_addr >> 12) & 0x3FF;
    PageDirectory *pd = &kernel_page_directory;
    PageTable *pt;
    if (!(pd->entries[pd_idx].value & PAGE_PRESENT))
    {
        pt = &kernel_page_tables[pd_idx];
        for (int i = 0; i < PAGE_ENTRIES; ++i)
        {
            pt->entries[i].value = 0;
        }
        pd->entries[pd_idx].value = ((uint32_t)pt & 0xFFFFF000) | PAGE_PRESENT | PAGE_RW;
    }
    else
    {
        // Use the statically allocated table (identity mapped in our case)
        pt = &kernel_page_tables[pd_idx];
    }
    pt->entries[pt_idx].value = (phys_addr & 0xFFFFF000) | (flags & 0xFFF) | PAGE_PRESENT;
    asm volatile("invlpg (%0)" : : "r"(virt_addr) : "memory");
}

/**
 * @brief Unmap a virtual page
 * @param virt_addr Virtual address
 */
void unmap_page(uint32_t virt_addr)
{
    uint32_t pd_idx = virt_addr >> 22;
    uint32_t pt_idx = (virt_addr >> 12) & 0x3FF;
    PageDirectory *pd = &kernel_page_directory;
    if (!(pd->entries[pd_idx].value & PAGE_PRESENT))
    {
        return;
    }
    // Use the statically allocated table (identity mapped in our case)
    PageTable *pt = &kernel_page_tables[pd_idx];
    pt->entries[pt_idx].value = 0;
    asm volatile("invlpg (%0)" : : "r"(virt_addr) : "memory");
}
