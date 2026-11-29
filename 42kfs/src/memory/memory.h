#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Size of a memory page (4 KB)
 */
#define PAGE_SIZE 4096 ///< Size of a memory page (4 KB)

/**
 * @brief Start address of kernel space (e.g. 0xC0000000)
 */
#define KERNEL_SPACE_START 0xC0000000 ///< Start address of kernel space

/**
 * @brief Start address of vmalloc area (virtual memory, non-contiguous physical)
 * @note Placed after kernel heap (which uses 0xC0000000 - 0xC0A00000)
 */
#define VMALLOC_START 0xC0A00000 ///< Start of kernel vmalloc area (after 10 MB kernel heap)

/**
 * @brief End address of vmalloc area
 * @note Limited by our page table configuration (0xC0C00000 = 12 MB offset)
 */
#define VMALLOC_END 0xC0C00000 ///< End of kernel vmalloc area (2 MB available)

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
 * @brief Page Table structure
 */
typedef struct PageTable
{
    PageEntry entries[PAGE_ENTRIES];
} PageTable;

/**
 * @brief Page Directory structure
 */
typedef struct PageDirectory
{
    PageEntry entries[PAGE_ENTRIES];
} PageDirectory;

/**
 * @brief Physical memory helpers (kernel heap - physically contiguous)
 */

/**
 * @brief Allocate physically contiguous kernel memory
 * @param size Size in bytes (will be aligned to 8 bytes)
 * @return Virtual address or NULL on failure
 * @note Uses a linked-list allocator with first-fit strategy.
 *       Memory is physically contiguous, suitable for DMA operations.
 */
void *kmalloc(uint32_t size);

/**
 * @brief Free memory allocated by kmalloc
 * @param ptr Pointer to free (use NULL-safe)
 * @note Automatically merges adjacent free blocks to reduce fragmentation.
 *       Validates pointer integrity using magic number.
 */
void kfree(void *ptr);

/**
 * @brief Get size of allocated memory
 * @param ptr Pointer to allocated memory
 * @return Size of the allocated block in bytes, or 0 if invalid pointer
 * @note Validates pointer integrity before returning size.
 */
uint32_t ksize(void *ptr);

/**
 * @brief Increment kernel heap break point
 * @param increment Number of bytes to increment
 * @return Pointer to the start of the newly allocated region, or NULL on failure
 * @note Similar to Unix sbrk(): returns the OLD break value before increment
 */
void *kbrk(uint32_t increment);

/**
 * @brief Virtual memory helpers (kernel vmalloc - physically non-contiguous)
 * @note Use vmalloc() for large kernel allocations where physical contiguity is not required.
 *       Physical pages may be scattered in RAM but appear contiguous in virtual address space.
 */

/**
 * @brief Allocate virtually contiguous kernel memory (physically non-contiguous)
 * @param size Size in bytes (will be rounded up to page size)
 * @return Virtual address or NULL on failure
 * @note Physical pages are allocated on-demand and may be scattered in RAM.
 *       Cannot be used for DMA operations that require physical contiguity.
 *       Uses a linked-list allocator with first-fit strategy.
 */
void *vmalloc(uint32_t size);

/**
 * @brief Free memory allocated by vmalloc
 * @param ptr Pointer to free (use NULL-safe)
 * @note Automatically merges adjacent free blocks to reduce fragmentation.
 *       Validates pointer integrity using magic number.
 *       Physical pages remain mapped for simplicity (could be optimized).
 */
void vfree(void *ptr);

/**
 * @brief Get size of vmalloc'd memory
 * @param ptr Pointer to allocated memory
 * @return Size of the allocated block in bytes, or 0 if invalid pointer
 * @note Validates pointer integrity before returning size.
 */
uint32_t vsize(void *ptr);

/**
 * @brief Increment vmalloc break point
 * @param increment Number of bytes to increment (will be rounded up to page size)
 * @return Pointer to the start of the newly allocated region, or NULL on failure
 * @note Similar to Unix sbrk(): returns the OLD break value before increment
 */
void *vbrk(uint32_t increment);

/**
 * @brief Initialize memory paging and kernel space
 */
void memory_init(void);

/**
 * @brief Reset kmalloc/vmalloc allocators (for testing purposes)
 * @warning This function is ONLY for testing. It resets the internal state
 *          of the allocators without freeing any physical pages.
 *          DO NOT use in production code.
 */
void memory_allocator_reset(void);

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
 * @brief Get the kernel page directory
 * @return Pointer to the kernel page directory
 */
PageDirectory *get_kernel_page_directory(void);

/**
 * @brief Get the kernel page directory
 * @return Pointer to kernel page directory
 */
PageDirectory *get_kernel_page_directory(void);

/**
 * @brief Convert physical address to virtual address (direct mapping)
 * @param phys_addr Physical address
 * @return Virtual address in kernel space
 * @note Uses direct mapping: virt = phys + KERNEL_SPACE_START (0xC0000000)
 *       Works for any physical address in the 64MB RAM range
 */
void *phys_to_virt(uint32_t phys_addr);

/**
 * @brief Convert virtual kernel address to physical address
 * @param virt_addr Virtual address in kernel space
 * @return Physical address
 * @note Uses direct mapping: phys = virt - KERNEL_SPACE_START (0xC0000000)
 *       Only works for kernel higher-half addresses (0xC0000000+)
 */
uint32_t virt_to_phys_kernel(void *virt_addr);

/**
 * @brief Create a new page directory for a process
 * @return Pointer to the new page directory, or NULL on failure
 * @note The page directory includes kernel mappings (higher half)
 */
PageDirectory *create_page_directory(void);

/**
 * @brief Clone an existing page directory (for fork)
 * @param src Source page directory to clone
 * @return Pointer to the cloned page directory, or NULL on failure
 * @note Implements Copy-On-Write (COW) semantics for user pages
 */
PageDirectory *clone_page_directory(PageDirectory *src);

/**
 * @brief Free a page directory and its associated page tables
 * @param page_dir Page directory to free
 * @note Does not free kernel pages (shared across all processes)
 */
void free_page_directory(PageDirectory *page_dir);

/**
 * @brief Switch to a different page directory (change CR3)
 * @param page_dir Page directory to switch to
 * @return Physical address of the page directory (CR3 value)
 */
uint32_t switch_page_directory(PageDirectory *page_dir);

/**
 * @brief Get physical address from virtual address in given page directory
 * @param page_dir Page directory to use
 * @param virt_addr Virtual address to translate
 * @return Physical address, or 0 if not mapped
 */
uint32_t virt_to_phys(PageDirectory *page_dir, uint32_t virt_addr);

/**
 * @brief Map a page in a specific page directory
 * @param page_dir Page directory to map in
 * @param virt_addr Virtual address
 * @param phys_addr Physical address
 * @param flags Access flags
 * @return true on success, false on failure
 */
bool map_page_in_directory(PageDirectory *page_dir, uint32_t virt_addr, uint32_t phys_addr, uint32_t flags);
