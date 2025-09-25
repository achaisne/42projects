/*
 * Central kernel header shim.
 * Route to the active architecture header so existing
 * #include "kernel.h" across the codebase keeps working.
 */
#pragma once

#define ALIGN_UP(x, align) (((x) + ((align) - 1)) & ~((align) - 1)) ///< Aligns x up to the next multiple of align

#include "x86.h"
#include "interrupts.h"
#include <stdint.h>
#include <stdbool.h>

/**
 * @brief Size of a memory page (4 KB)
 */
#define PAGE_SIZE 4096 ///< Size of a memory page (4 KB)

/**
 * @brief Start address of kernel space (e.g. 0xC0000000)
 */
#define KERNEL_SPACE_START 0xC0000000 ///< Start address of kernel space

/**
 * @brief End address of user space (e.g. 0xBFFFFFFF)
 */
#define USER_SPACE_END 0xBFFFFFFF ///< End address of user space

/**
 * @brief Number of entries in a page directory/table
 */
#define PAGE_ENTRIES 1024 ///< Number of entries in a page directory/table

/**
 * @brief Flags for memory access rights
 */
#define PAGE_PRESENT 0x1        ///< Page is present in memory
#define PAGE_RW 0x2             ///< Page is writable
#define PAGE_USER 0x4           ///< Page is accessible from user mode
#define PAGE_WRITE_THROUGH 0x8  ///< Write-through caching enabled
#define PAGE_CACHE_DISABLE 0x10 ///< Caching disabled for this page

/**
 * @brief Page entry structure for directory/table
 */
typedef struct PageEntry
{
    uint32_t value;
} PageEntry;

/**
 * @brief Page Directory structure
 */
typedef struct PageDirectory
{
    PageEntry entries[PAGE_ENTRIES];
} PageDirectory;

/**
 * @brief Page Table structure
 */
typedef struct PageTable
{
    PageEntry entries[PAGE_ENTRIES];
} PageTable;

/**
 * @brief Initialize memory paging
 */
void memory_init(void);

/**
 * @brief Allocate a physical memory page
 * @return Physical address of the allocated page
 */
uint32_t alloc_phys_page(void);

/**
 * @brief Free a physical memory page
 * @param addr Physical address to free
 */
void free_phys_page(uint32_t addr);

/**
 * @brief Map a virtual page to a physical page
 * @param virt_addr Virtual address
 * @param phys_addr Physical address
 * @param flags Access flags
 */
void map_page(uint32_t virt_addr, uint32_t phys_addr, uint32_t flags);

/**
 * @brief Unmap a virtual page
 * @param virt_addr Virtual address
 */
void unmap_page(uint32_t virt_addr);

/**
 * @brief Physical memory helpers
 */
void *kmalloc(uint32_t size);
void kfree(void *ptr);
uint32_t ksize(void *ptr);
void *kbrk(uint32_t increment);

/**
 * @brief Virtual memory helpers
 */
void *vmalloc(uint32_t size);
void vfree(void *ptr);
uint32_t vsize(void *ptr);
void *vbrk(uint32_t increment);

/**
 * @brief Kernel panic handler
 * @param msg Error message
 * @param fatal true = stop kernel, false = only print
 */
void kernel_panic(const char *msg, bool fatal);
