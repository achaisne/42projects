#include "memory/memory.h"
#include <stdint.h>
#include "kernel.h"
#include "libc.h"
#include "printk.h"

// Macros locales
#define MAX_PHYS_MEM (64 * 1024 * 1024) // 64 MB max
#define PHYS_PAGES (MAX_PHYS_MEM / PAGE_SIZE)
#define BLOCK_MAGIC 0x4D454D42 ///< "MEMB" magic number for block validation
#define MIN_ALLOC_SIZE 16      ///< Minimum allocation size (includes header)
#define MAX_PAGE_TABLES                                                                                                \
    32 ///< Maximum number of pre-allocated page tables (16 for 64MB direct map + 16 for kernel/vmalloc)

// Variables globales statiques
/**
 * @brief Start address of the kernel heap (after initial mapping)
 */
static uint32_t kernel_heap_start = KERNEL_SPACE_START + (1 << 20);        // After initial mapping
static uint32_t kernel_heap_end = KERNEL_SPACE_START + (10 * 1024 * 1024); // 10 MB limit
static uint32_t kernel_heap_brk = 0;
static uint32_t vmalloc_brk = 0;
static PageDirectory kernel_page_directory __attribute__((aligned(PAGE_SIZE)));
static PageTable kernel_page_tables[MAX_PAGE_TABLES] __attribute__((aligned(PAGE_SIZE)));
static uint8_t phys_bitmap[PHYS_PAGES / 8] = {0};

/**
 * @brief Memory block header structure for linked-list allocator
 */
typedef struct MemBlock
{
    uint32_t magic; ///< Magic number for validation (0x4D454D42 = "MEMB")
    uint32_t size;  ///< Size of the block (excluding header)
    bool is_free;   ///< true if block is free, false if allocated
    // uint8_t padding[3];    ///< Padding to align structure to 8 bytes
    struct MemBlock *next; ///< Pointer to next block in the list
    struct MemBlock *prev; ///< Pointer to previous block in the list
} MemBlock;

static MemBlock *kmalloc_head = NULL; ///< Head of kmalloc free list
static MemBlock *vmalloc_head = NULL; ///< Head of vmalloc free list
static uint32_t vmalloc_count = 0;    ///< Debug: count vmalloc calls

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
 * @brief Find or create a memory block for allocation (first-fit strategy)
 * @param head Pointer to the head of the block list
 * @param size Requested size in bytes
 * @param heap_brk Pointer to the current heap break
 * @param heap_end End of the heap region
 * @param is_vmalloc true if allocating in vmalloc area, false for kmalloc
 * @return Pointer to the allocated block, or NULL on failure
 */
static MemBlock *find_free_block(MemBlock **head, uint32_t size, uint32_t *heap_brk, uint32_t heap_end,
                                 bool is_vmalloc);
/**
 * @brief Split a block if it's large enough to hold the requested size plus another block
 * @param block Block to potentially split
 * @param size Requested size (excluding header)
 */
static void split_block(MemBlock *block, uint32_t size);
/**
 * @brief Merge adjacent free blocks to reduce fragmentation
 * @param block Block to start merging from
 */
static void merge_free_blocks(MemBlock *block);

/**
 * @brief Find or create a memory block for allocation (first-fit strategy)
 * @param head Pointer to the head of the block list
 * @param size Requested size in bytes
 * @param heap_brk Pointer to the current heap break
 * @param heap_end End of the heap region
 * @param is_vmalloc true if allocating in vmalloc area, false for kmalloc
 * @return Pointer to the allocated block, or NULL on failure
 */
static MemBlock *find_free_block(MemBlock **head, uint32_t size, uint32_t *heap_brk, uint32_t heap_end, bool is_vmalloc)
{
    MemBlock *current = *head;

    // First-fit: search for a free block large enough
    while (current != NULL)
    {
        if (current->is_free && current->size >= size)
        {
            current->is_free = false;
            // Only split for kmalloc (fine-grained), not for vmalloc (page-aligned)
            if (!is_vmalloc)
            {
                split_block(current, size);
            }
            return current;
        }
        current = current->next;
    }

    // No suitable free block found, allocate new memory from heap
    size_t total_size = sizeof(MemBlock) + size;
    total_size = ALIGN_UP(total_size, (is_vmalloc ? PAGE_SIZE : 8));

    if (*heap_brk == 0)
    {
        *heap_brk = (is_vmalloc ? VMALLOC_START : kernel_heap_start);
    }

    if (*heap_brk + total_size > heap_end)
    {
        printk("[ERROR] Out of memory: heap_brk=0x%x, total_size=%u, heap_end=0x%x\n", *heap_brk, (uint32_t)total_size,
               heap_end);
        return NULL; // Out of memory
    }

    // For vmalloc, map physical pages as needed
    if (is_vmalloc)
    {
        uint32_t pages_needed = ALIGN_UP(total_size, PAGE_SIZE) / PAGE_SIZE;
        for (uint32_t i = 0; i < pages_needed; i++)
        {
            uint32_t virt_addr = *heap_brk + (i * PAGE_SIZE);
            uint32_t phys_addr = alloc_phys_page();
            if (phys_addr == 0)
            {
                printk("[ERROR] vmalloc: out of physical pages (needed %u pages)\n", pages_needed);
                return NULL; // Out of physical memory
            }
            map_page(virt_addr, phys_addr, PAGE_RW);
        }
    }

    MemBlock *new_block = (MemBlock *)(*heap_brk);
    new_block->magic = BLOCK_MAGIC;
    // For vmalloc: store the requested aligned size (not total_size - header)
    // For kmalloc: store the actual usable size
    new_block->size = size;
    new_block->is_free = false;
    new_block->next = NULL;
    new_block->prev = NULL;

    *heap_brk += total_size;

    // Insert at head of list
    if (*head != NULL)
    {
        new_block->next = *head;
        (*head)->prev = new_block;
    }
    *head = new_block;

    return new_block;
}

/**
 * @brief Split a block if it's large enough to hold the requested size plus another block
 * @param block Block to potentially split
 * @param size Requested size (excluding header)
 */
static void split_block(MemBlock *block, uint32_t size)
{
    if (block->size >= size + sizeof(MemBlock) + MIN_ALLOC_SIZE)
    {
        // Create new free block from remaining space
        MemBlock *new_block = (MemBlock *)((uint8_t *)block + sizeof(MemBlock) + size);
        new_block->magic = BLOCK_MAGIC;
        new_block->size = block->size - size - sizeof(MemBlock);
        new_block->is_free = true;
        new_block->next = block->next;
        new_block->prev = block;

        if (block->next != NULL)
        {
            block->next->prev = new_block;
        }

        block->next = new_block;
        block->size = size;
    }
}

/**
 * @brief Merge adjacent free blocks to reduce fragmentation
 * @param block Block to start merging from
 */
static void merge_free_blocks(MemBlock *block)
{
    if (block == NULL || !block->is_free)
    {
        return;
    }

    // Merge with next block if it's free
    while (block->next != NULL && block->next->is_free)
    {
        MemBlock *next = block->next;
        block->size += sizeof(MemBlock) + next->size;
        block->next = next->next;
        if (next->next != NULL)
        {
            next->next->prev = block;
        }
    }

    // Merge with previous block if it's free
    if (block->prev != NULL && block->prev->is_free)
    {
        merge_free_blocks(block->prev);
    }
}

/**
 * @brief Allocate memory in kernel space (linked-list allocator)
 * @param size Size in bytes
 * @return Pointer to allocated memory or NULL
 */
void *kmalloc(uint32_t size)
{
    if (size == 0)
    {
        return NULL;
    }

    size = ALIGN_UP(size, 8);

    MemBlock *block = find_free_block(&kmalloc_head, size, &kernel_heap_brk, kernel_heap_end, false);
    if (block == NULL)
    {
        return NULL;
    }

    // Return pointer to memory area after the header
    return (void *)((uint8_t *)block + sizeof(MemBlock));
}

/**
 * @brief Free memory allocated by kmalloc
 * @param ptr Pointer to free
 */
void kfree(void *ptr)
{
    if (ptr == NULL)
    {
        return;
    }

    // Get block header (stored before the user pointer)
    MemBlock *block = (MemBlock *)((uint8_t *)ptr - sizeof(MemBlock));

    // Validate magic number
    if (block->magic != BLOCK_MAGIC)
    {
        kernel_panic("kfree: invalid pointer or corrupted block header", false);
        return;
    }

    if (block->is_free)
    {
        kernel_panic("kfree: double free detected", false);
        return;
    }

    // Mark block as free
    block->is_free = true;

    // Merge with adjacent free blocks to reduce fragmentation
    merge_free_blocks(block);
}

/**
 * @brief Get size of allocated memory
 * @param ptr Pointer to allocated memory
 * @return Size of the allocated block in bytes, or 0 if invalid
 */
uint32_t ksize(void *ptr)
{
    if (ptr == NULL)
    {
        return 0;
    }

    // Get block header
    MemBlock *block = (MemBlock *)((uint8_t *)ptr - sizeof(MemBlock));

    // Validate magic number
    if (block->magic != BLOCK_MAGIC)
    {
        kernel_panic("ksize: invalid pointer or corrupted block header", false);
        return 0;
    }

    return block->size;
}

/**
 * @brief Increment kernel heap break point
 * @param increment Number of bytes to increment
 * @return Pointer to the start of the newly allocated region, or NULL on failure
 * @note Similar to Unix sbrk(): returns the OLD break value before increment
 */
void *kbrk(uint32_t increment)
{
    if (increment == 0)
    {
        return (void *)kernel_heap_brk;
    }

    if (kernel_heap_brk == 0)
    {
        kernel_heap_brk = kernel_heap_start;
    }

    increment = ALIGN_UP(increment, 8);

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
    vmalloc_count++;

    if (size == 0)
    {
        return NULL;
    }

    size = ALIGN_UP(size, PAGE_SIZE);

    MemBlock *block = find_free_block(&vmalloc_head, size, &vmalloc_brk, VMALLOC_END, true);
    if (block == NULL)
    {
        return NULL;
    }

    void *result = (void *)((uint8_t *)block + sizeof(MemBlock));

    return result;
}

/**
 * @brief Free memory allocated by vmalloc
 * @param ptr Pointer to free
 */
void vfree(void *ptr)
{
    if (ptr == NULL)
    {
        return;
    }

    // Get block header (stored before the user pointer)
    MemBlock *block = (MemBlock *)((uint8_t *)ptr - sizeof(MemBlock));

    // Validate magic number
    if (block->magic != BLOCK_MAGIC)
    {
        kernel_panic("vfree: invalid pointer or corrupted block header", false);
        return;
    }

    if (block->is_free)
    {
        kernel_panic("vfree: double free detected", false);
        return;
    }

    // Mark block as free
    block->is_free = true;

    // Note: We don't unmap pages here for simplicity
    // In a production kernel, you would unmap and free physical pages

    // Merge with adjacent free blocks to reduce fragmentation
    merge_free_blocks(block);
}

/**
 * @brief Get size of vmalloc'd memory
 * @param ptr Pointer to allocated memory
 * @return Size of the allocated block in bytes, or 0 if invalid
 */
uint32_t vsize(void *ptr)
{
    if (ptr == NULL)
    {
        return 0;
    }

    // Get block header
    MemBlock *block = (MemBlock *)((uint8_t *)ptr - sizeof(MemBlock));

    // Validate magic number
    if (block->magic != BLOCK_MAGIC)
    {
        kernel_panic("vsize: invalid pointer or corrupted block header", false);
        return 0;
    }

    return block->size;
}

/**
 * @brief Increment vmalloc break point
 * @param increment Number of bytes to increment (will be rounded up to page size)
 * @return Pointer to the start of the newly allocated region, or NULL on failure
 * @note Similar to Unix sbrk(): returns the OLD break value before increment
 */
void *vbrk(uint32_t increment)
{
    if (increment == 0)
    {
        return (void *)vmalloc_brk;
    }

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
    // Initialize page directory to zero
    for (uint32_t i = 0; i < PAGE_ENTRIES; ++i)
    {
        kernel_page_directory.entries[i].value = 0;
    }

    // Initialize pre-allocated page tables to zero
    for (uint32_t i = 0; i < MAX_PAGE_TABLES; ++i)
    {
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

    // Reserve physical pages occupied by the kernel + kernel heap (0 -> kernel_heap_end)
    uint32_t reserved_bytes = kernel_heap_end - KERNEL_SPACE_START;
    uint32_t reserved_pages = ALIGN_UP(reserved_bytes, PAGE_SIZE) / PAGE_SIZE;
    for (uint32_t i = 0; i < reserved_pages; ++i)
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

    // Higher-half direct mapping: map ALL physical RAM (0xC0000000 -> 0x0)
    // This allows accessing any physical address via: virt = phys + KERNEL_SPACE_START
    // Map 64 MB starting at KERNEL_SPACE_START to physical 0x0-0x04000000
    for (uint32_t offset = 0; offset < MAX_PHYS_MEM; offset += PAGE_SIZE)
    {
        map_page(KERNEL_SPACE_START + offset, offset, PAGE_RW);
    }

    // Enable paging
    asm volatile("mov %0, %%cr3" : : "r"(&kernel_page_directory));
    uint32_t cr0;
    asm volatile("mov %%cr0, %0" : "=r"(cr0));
    cr0 |= 0x80000001;
    asm volatile("mov %0, %%cr0" : : "r"(cr0));

    // Flush TLB completely by reloading CR3
    asm volatile("mov %%cr3, %0" : "=r"(cr0));
    asm volatile("mov %0, %%cr3" : : "r"(cr0));

    printk("[MEMORY] Paging enabled: identity (0x0->0x0) + direct mapping (0xC0000000->0x0, 64MB)\n");
}

/**
 * @brief Reset kmalloc/vmalloc allocators (for testing purposes)
 * @warning This function is ONLY for testing. It resets the internal state
 *          of the allocators without freeing any physical pages.
 *          DO NOT use in production code.
 */
void memory_allocator_reset(void)
{
    kmalloc_head = NULL;
    vmalloc_head = NULL;
    kernel_heap_brk = 0;
    vmalloc_brk = 0;
    vmalloc_count = 0;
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

    // We need to use a mapping from pd_idx to our limited page table array
    // For identity mapping (0x0-0x2800000): pd_idx = 0-9, use page_table[0-9]
    // For higher-half direct map (0xC0000000-0xC4000000): pd_idx = 768-783, use page_table[10-25]
    // With 32 page tables, we can map 10*4MB (identity) + 16*4MB (direct map) = 104 MB total

    uint32_t pt_array_idx;
    if (pd_idx < 10)
    {
        // Identity mapping: first 10 PD entries (0-9) -> page_table[0-9]
        pt_array_idx = pd_idx;
    }
    else if (pd_idx >= 768 && pd_idx <= 783)
    {
        // Higher-half direct mapping: PD entries 768-783 (0xC0000000-0xC4000000) -> page_table[10-25]
        // This maps 16 * 4MB = 64 MB of physical RAM
        pt_array_idx = 10 + (pd_idx - 768);
        if (pt_array_idx >= MAX_PAGE_TABLES)
        {
            kernel_panic("map_page: out of page table slots for higher-half", false);
            return;
        }
    }
    else
    {
        // For vmalloc or other areas, we don't have pre-allocated page tables
        // This is a limitation of our simple implementation
        printk("[ERROR] map_page: cannot map pd_idx=%u (virt=0x%x), out of range\n", pd_idx, virt_addr);
        printk("[ERROR] Only identity (0x0-0x2800000) and direct map (0xC0000000-0xC4000000) are supported\n");
        kernel_panic("map_page: page table index out of range", false);
        return;
    }

    if (!(pd->entries[pd_idx].value & PAGE_PRESENT))
    {
        pt = &kernel_page_tables[pt_array_idx];
        for (uint32_t i = 0; i < PAGE_ENTRIES; ++i)
        {
            pt->entries[i].value = 0;
        }
        // Convert virtual address to physical address for page directory entry
        uint32_t pt_phys = ((uint32_t)pt >= KERNEL_SPACE_START) ? ((uint32_t)pt - KERNEL_SPACE_START) : (uint32_t)pt;
        pd->entries[pd_idx].value = (pt_phys & 0xFFFFF000) | PAGE_PRESENT | PAGE_RW;
    }
    else
    {
        // Get physical address from page directory entry
        // Use identity mapping to access it (physical address 0x0-0xA00000 is mapped to 0x0-0xA00000)
        uint32_t pt_phys = pd->entries[pd_idx].value & 0xFFFFF000;
        pt = (PageTable *)pt_phys;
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

    // Use the same mapping logic as map_page
    uint32_t pt_array_idx;
    if (pd_idx < 10)
    {
        pt_array_idx = pd_idx;
    }
    else if (pd_idx >= 768 && pd_idx <= 783)
    {
        pt_array_idx = 10 + (pd_idx - 768);
        if (pt_array_idx >= MAX_PAGE_TABLES)
        {
            return;
        }
    }
    else
    {
        return;
    }

    PageTable *pt = &kernel_page_tables[pt_array_idx];
    pt->entries[pt_idx].value = 0;
    asm volatile("invlpg (%0)" : : "r"(virt_addr) : "memory");
}

PageDirectory *get_kernel_page_directory(void)
{
    return &kernel_page_directory;
}

/**
 * @brief Convert physical address to virtual address (direct mapping)
 * @param phys_addr Physical address
 * @return Virtual address in kernel space
 * @note Uses the direct mapping: virt = phys + KERNEL_SPACE_START
 */
void *phys_to_virt(uint32_t phys_addr)
{
    return (void *)(phys_addr + KERNEL_SPACE_START);
}

/**
 * @brief Convert virtual kernel address to physical address
 * @param virt_addr Virtual address in kernel space
 * @return Physical address
 * @note Uses the direct mapping: phys = virt - KERNEL_SPACE_START
 */
uint32_t virt_to_phys_kernel(void *virt_addr)
{
    return (uint32_t)virt_addr - KERNEL_SPACE_START;
}

PageDirectory *create_page_directory(void)
{
    // Allocate physical page for page directory
    uint32_t pd_phys = alloc_phys_page();
    if (pd_phys == 0)
    {
        printk("[MEMORY] Failed to allocate page directory\n");
        return NULL;
    }

    // Access via direct mapping (no temp mapping needed!)
    PageDirectory *new_pd = (PageDirectory *)phys_to_virt(pd_phys);

    // Zero out the page directory
    memset((void *)new_pd, 0, PAGE_SIZE);

    // Copy identity mapping for kernel code (first 10 MB)
    // Entries 0-9 map 0x0-0x2800000 (identity, needed for kernel execution)
    for (uint32_t i = 0; i < 10; i++)
    {
        new_pd->entries[i].value = kernel_page_directory.entries[i].value;
    }

    // Copy kernel mappings (higher half 0xC0000000+)
    // Entries 768-1023 are kernel space (3GB-4GB)
    for (uint32_t i = 768; i < 1024; i++)
    {
        new_pd->entries[i].value = kernel_page_directory.entries[i].value;
    }

    // Return the physical address as the page directory pointer
    // (it will be used with CR3, which expects physical addresses)
    return (PageDirectory *)pd_phys;
}

PageDirectory *clone_page_directory(PageDirectory *src)
{
    if (src == NULL)
    {
        return NULL;
    }

    // Create new page directory with kernel mappings
    PageDirectory *new_pd = create_page_directory();
    if (new_pd == NULL)
    {
        return NULL;
    }

    uint32_t new_pd_phys = (uint32_t)new_pd;

    // Access source and destination via direct mapping
    PageDirectory *src_mapped = (PageDirectory *)phys_to_virt((uint32_t)src);
    PageDirectory *new_pd_mapped = (PageDirectory *)phys_to_virt(new_pd_phys);

    // Clone user space mappings (entries 0-767)
    for (uint32_t i = 0; i < 768; i++)
    {
        if (src_mapped->entries[i].value & PAGE_PRESENT)
        {
            // Allocate new page table
            uint32_t pt_phys = alloc_phys_page();
            if (pt_phys == 0)
            {
                free_page_directory(new_pd);
                return NULL;
            }

            // Access both page tables via direct mapping
            uint32_t src_pt_phys = src_mapped->entries[i].value & ~0xFFF;
            PageTable *src_pt = (PageTable *)phys_to_virt(src_pt_phys);
            PageTable *new_pt = (PageTable *)phys_to_virt(pt_phys);

            // Clone each page table entry with DEEP COPY of physical pages
            for (uint32_t j = 0; j < PAGE_ENTRIES; j++)
            {
                if (src_pt->entries[j].value & PAGE_PRESENT)
                {
                    // Allocate new physical page for this entry
                    uint32_t new_page_phys = alloc_phys_page();
                    if (new_page_phys == 0)
                    {
                        // Cleanup already allocated pages in this table
                        for (uint32_t k = 0; k < j; k++)
                        {
                            if (new_pt->entries[k].value & PAGE_PRESENT)
                            {
                                uint32_t phys = new_pt->entries[k].value & ~0xFFF;
                                free_phys_page(phys);
                            }
                        }
                        free_phys_page(pt_phys);
                        free_page_directory(new_pd);
                        return NULL;
                    }

                    // Copy page content from source to destination (DEEP COPY)
                    uint32_t src_page_phys = src_pt->entries[j].value & ~0xFFF;
                    void *src_page_virt = (void *)phys_to_virt(src_page_phys);
                    void *new_page_virt = (void *)phys_to_virt(new_page_phys);
                    memcpy(new_page_virt, src_page_virt, PAGE_SIZE);

                    // Copy flags from source entry
                    uint32_t flags = src_pt->entries[j].value & 0xFFF;
                    new_pt->entries[j].value = new_page_phys | flags;
                }
                else
                {
                    // Entry not present, just copy it
                    new_pt->entries[j].value = src_pt->entries[j].value;
                }
            }

            // Set page directory entry
            uint32_t flags = src_mapped->entries[i].value & 0xFFF;
            new_pd_mapped->entries[i].value = pt_phys | flags;
        }
    }

    return new_pd;
}

void free_page_directory(PageDirectory *page_dir)
{
    if (page_dir == NULL || page_dir == &kernel_page_directory)
    {
        return;
    }

    uint32_t pd_phys = (uint32_t)page_dir;

    // Access via direct mapping
    PageDirectory *pd_mapped = (PageDirectory *)phys_to_virt(pd_phys);

    // Free user space page tables (entries 0-767)
    for (uint32_t i = 0; i < 768; i++)
    {
        if (pd_mapped->entries[i].value & PAGE_PRESENT)
        {
            uint32_t pt_phys = pd_mapped->entries[i].value & ~0xFFF;

            // Access page table via direct mapping
            PageTable *pt = (PageTable *)phys_to_virt(pt_phys);

            // Free all physical pages in this page table
            for (uint32_t j = 0; j < PAGE_ENTRIES; j++)
            {
                if (pt->entries[j].value & PAGE_PRESENT)
                {
                    uint32_t phys = pt->entries[j].value & ~0xFFF;
                    free_phys_page(phys);
                }
            }

            // Free the page table itself
            free_phys_page(pt_phys);
        }
    }

    // Free the page directory
    free_phys_page(pd_phys);
}

uint32_t switch_page_directory(PageDirectory *page_dir)
{
    if (page_dir == NULL)
    {
        return 0;
    }

    // Get physical address of page directory
    uint32_t pd_phys = (uint32_t)page_dir;

    // Load CR3 with new page directory
    __asm__ volatile("mov %0, %%cr3" : : "r"(pd_phys) : "memory");

    return pd_phys;
}

uint32_t virt_to_phys(PageDirectory *page_dir, uint32_t virt_addr)
{
    if (page_dir == NULL)
    {
        page_dir = &kernel_page_directory;
    }

    uint32_t pd_idx = virt_addr >> 22;
    uint32_t pt_idx = (virt_addr >> 12) & 0x3FF;
    uint32_t offset = virt_addr & 0xFFF;

    // Convert page_dir to virtual address if it's physical (direct mapping)
    uint32_t pd_phys = (uint32_t)page_dir;
    PageDirectory *pd_mapped;
    if (pd_phys >= KERNEL_SPACE_START)
    {
        // Already a virtual address
        pd_mapped = page_dir;
    }
    else
    {
        // Physical address, convert via direct mapping
        pd_mapped = (PageDirectory *)phys_to_virt(pd_phys);
    }

    // Check if page directory entry is present
    if (!(pd_mapped->entries[pd_idx].value & PAGE_PRESENT))
    {
        return 0;
    }

    // Get page table physical address and convert to virtual
    uint32_t pt_phys = pd_mapped->entries[pd_idx].value & ~0xFFF;
    PageTable *pt = (PageTable *)phys_to_virt(pt_phys);

    // Check if page table entry is present
    if (!(pt->entries[pt_idx].value & PAGE_PRESENT))
    {
        return 0;
    }

    // Get physical page and add offset
    uint32_t phys_page = pt->entries[pt_idx].value & ~0xFFF;
    return phys_page + offset;
}

bool map_page_in_directory(PageDirectory *page_dir, uint32_t virt_addr, uint32_t phys_addr, uint32_t flags)
{
    if (page_dir == NULL)
    {
        return false;
    }

    uint32_t pd_phys = (uint32_t)page_dir;
    uint32_t pd_idx = virt_addr >> 22;
    uint32_t pt_idx = (virt_addr >> 12) & 0x3FF;

    // Access page directory via direct mapping
    PageDirectory *pd_mapped = (PageDirectory *)phys_to_virt(pd_phys);

    // Check if page table exists
    if (!(pd_mapped->entries[pd_idx].value & PAGE_PRESENT))
    {
        // Allocate new page table
        uint32_t pt_phys = alloc_phys_page();
        if (pt_phys == 0)
        {
            return false;
        }

        // Zero it via direct mapping
        PageTable *pt = (PageTable *)phys_to_virt(pt_phys);
        memset((void *)pt, 0, PAGE_SIZE);

        // Set page directory entry
        pd_mapped->entries[pd_idx].value = pt_phys | PAGE_PRESENT | PAGE_RW | PAGE_USER;
    }

    // Get page table physical address and access it via direct mapping
    uint32_t pt_phys = pd_mapped->entries[pd_idx].value & ~0xFFF;
    PageTable *pt = (PageTable *)phys_to_virt(pt_phys);

    // Set page table entry
    pt->entries[pt_idx].value = (phys_addr & ~0xFFF) | flags;

    // Invalidate TLB
    __asm__ volatile("invlpg (%0)" : : "r"(virt_addr) : "memory");

    return true;
}
