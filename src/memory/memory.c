// Bump allocator for kernel
#include <stdint.h>
#include "memory/memory.h"
#include "kernel.h"
#include "libc.h"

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
static uint32_t user_heap_start = 0x100000;
static uint32_t user_heap_end = USER_SPACE_END;
static uint32_t user_heap_brk = 0;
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

void kfree(void *ptr)
{
    // Bump allocator: no real free
    (void)ptr;
}

uint32_t ksize(void *ptr)
{
    // Not supported in bump allocator
    (void)ptr;
    return 0;
}

void *kbrk(uint32_t increment)
{
    if (kernel_heap_brk == 0)
        kernel_heap_brk = kernel_heap_start;
    if (kernel_heap_brk + increment > kernel_heap_end)
        return NULL;
    kernel_heap_brk += increment;
    return (void *)kernel_heap_brk;
}

void *vmalloc(uint32_t size)
{
    if (user_heap_brk == 0)
        user_heap_brk = user_heap_start;
    size = ALIGN_UP(size, 8);
    if (user_heap_brk + size > user_heap_end)
        return NULL;
    void *ptr = (void *)user_heap_brk;
    user_heap_brk += size;
    return ptr;
}

void vfree(void *ptr)
{
    // Bump allocator: no real free
    (void)ptr;
}

uint32_t vsize(void *ptr)
{
    // Not supported in bump allocator
    (void)ptr;
    return 0;
}

void *vbrk(uint32_t increment)
{
    if (user_heap_brk == 0)
        user_heap_brk = user_heap_start;
    if (user_heap_brk + increment > user_heap_end)
        return NULL;
    user_heap_brk += increment;
    return (void *)user_heap_brk;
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
    // Initialize physical bitmap
    for (uint32_t i = 0; i < sizeof(phys_bitmap); ++i)
    {
        phys_bitmap[i] = 0;
    }
    // Map kernel space (e.g. 0xC0000000 to 0xC0000000 + 1MB)
    for (uint32_t addr = KERNEL_SPACE_START; addr < KERNEL_SPACE_START + (1 << 20); addr += PAGE_SIZE)
    {
        uint32_t phys = addr - KERNEL_SPACE_START + 0x100000;
        map_page(addr, phys, PAGE_RW);
    }
    // Enable paging
    asm volatile("mov %0, %%cr3" : : "r"(&kernel_page_directory));
    uint32_t cr0;
    asm volatile("mov %%cr0, %0" : "=r"(cr0));
    cr0 |= 0x80000001;
    asm volatile("mov %0, %%cr0" : : "r"(cr0));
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
        pt = (PageTable *)(pd->entries[pd_idx].value & 0xFFFFF000);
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
        return;
    PageTable *pt = (PageTable *)(pd->entries[pd_idx].value & 0xFFFFF000);
    pt->entries[pt_idx].value = 0;
    asm volatile("invlpg (%0)" : : "r"(virt_addr) : "memory");
}
