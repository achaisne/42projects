#include "process.h"
#include "../lib/printk.h"
#include "../lib/libc/libc.h"
#include "../memory/memory.h"
#include "../interrupt/interrupts.h"
#include "ipc.h"

/**
 * @brief External assembly function for context switching
 * @param prev Previous process
 * @param next Next process
 */
extern void process_switch_context(Process *prev, Process *next);

/**
 * @brief External assembly function for first-time process execution
 * @param process Process to start for the first time
 */
extern void process_first_run(Process *process) __attribute__((noreturn));

/**
 * @brief Process table (static allocation)
 */
static Process process_table[MAX_PROCESSES];

/**
 * @brief Current running process
 */
static Process *current_process = NULL;

/**
 * @brief Next available PID
 */
static uint32_t next_pid = 1;

/**
 * @brief Idle process (runs when no other process is ready)
 */
static Process *idle_process = NULL;

/**
 * @brief Ready queue head (simple round-robin for now)
 */
static Process *ready_queue_head = NULL;
static Process *ready_queue_tail = NULL;

/**
 * @brief Find a free process slot
 * @return Pointer to free process, or NULL if table is full
 */
static Process *find_free_process_slot(void)
{
    for (uint32_t i = 0; i < MAX_PROCESSES; i++)
    {
        if (process_table[i].state == PROCESS_UNUSED)
        {
            return &process_table[i];
        }
    }
    return NULL;
}

/**
 * @brief Add process to ready queue
 * @param process Process to add
 */
static void add_to_ready_queue(Process *process)
{
    if (ready_queue_head == NULL)
    {
        ready_queue_head = process;
        ready_queue_tail = process;
        process->sibling_next = NULL;
    }
    else
    {
        ready_queue_tail->sibling_next = process;
        ready_queue_tail = process;
        process->sibling_next = NULL;
    }
}

/**
 * @brief Remove process from ready queue
 * @param process Process to remove
 */
void remove_from_ready_queue(Process *process)
{
    if (ready_queue_head == NULL)
    {
        return;
    }

    if (ready_queue_head == process)
    {
        ready_queue_head = process->sibling_next;
        if (ready_queue_tail == process)
        {
            ready_queue_tail = NULL;
        }
        process->sibling_next = NULL;
        return;
    }

    Process *prev = ready_queue_head;
    while (prev->sibling_next != NULL && prev->sibling_next != process)
    {
        prev = prev->sibling_next;
    }

    if (prev->sibling_next == process)
    {
        prev->sibling_next = process->sibling_next;
        if (ready_queue_tail == process)
        {
            ready_queue_tail = prev;
        }
        process->sibling_next = NULL;
    }
}

/**
 * @brief Idle process function (runs when no process is ready)
 */
static void idle_process_function(void)
{
    while (true)
    {
        __asm__ volatile("hlt");
    }
}

/**
 * @brief Wrapper for process entry point (ensures proper exit)
 */

/**
 * @brief Clean up all process resources
 */
static void cleanup_process(Process *process)
{
    if (process == NULL || process->state == PROCESS_UNUSED)
    {
        return;
    }

    // Clean up signal queue
    while (process->signals.queue_head != NULL)
    {
        SignalQueueEntry *entry = process->signals.queue_head;
        process->signals.queue_head = entry->next;
        kfree(entry);
    }
    process->signals.queue_tail = NULL;
    process->signals.pending_mask = 0;

    // Free page directory if allocated
    if (process->memory.page_dir != NULL)
    {
        free_page_directory(process->memory.page_dir);
        process->memory.page_dir = NULL;
    }

    // Reset has_run flag
    process->has_run = false;

    // Mark as unused
    process->state = PROCESS_UNUSED;
    process->pid = 0;
}

void process_init(void)
{
    // Clean up existing processes if reinitializing
    for (uint32_t i = 0; i < MAX_PROCESSES; i++)
    {
        if (process_table[i].state != PROCESS_UNUSED)
        {
            cleanup_process(&process_table[i]);
        }
    }

    // Reset process table
    for (uint32_t i = 0; i < MAX_PROCESSES; i++)
    {
        process_table[i].state = PROCESS_UNUSED;
        process_table[i].pid = 0;
    }

    // Reset global state
    next_pid = 1;
    current_process = NULL;
    idle_process = NULL;
    ready_queue_head = NULL;
    ready_queue_tail = NULL;

    // Initialize IPC subsystem (socket communication helpers)
    ipc_init();

    // Create idle process (PID 0)
    idle_process = process_create(idle_process_function, "idle", 0);
    if (idle_process == NULL)
    {
        printk("Failed to create idle process\n");
        return;
    }

    idle_process->pid = 0;
    idle_process->priority = 255;          // Lowest priority
    idle_process->state = PROCESS_RUNNING; // Idle is always running when no other process is ready

    // Remove idle from ready queue (it should never be in the queue)
    remove_from_ready_queue(idle_process);

    current_process = idle_process;

    printk("Process subsystem initialized (idle PID: %u)\n", idle_process->pid);
}

Process *process_create(void (*entry_point)(void), const char *name, uint32_t uid)
{
    if (entry_point == NULL)
    {
        return NULL;
    }

    // Find free process slot
    Process *process = find_free_process_slot();
    if (process == NULL)
    {
        printk("Process table full\n");
        return NULL;
    }

    // Initialize process structure
    memset(process, 0, sizeof(Process));
    process->pid = next_pid++;
    process->state = PROCESS_READY;
    process->uid = uid;
    process->priority = 10; // Default priority

    // Copy name
    if (name != NULL)
    {
        size_t name_len = strlen(name);
        size_t copy_len = name_len < sizeof(process->name) - 1 ? name_len : sizeof(process->name) - 1;
        memcpy(process->name, name, copy_len);
        process->name[copy_len] = '\0';
    }
    else
    {
        memcpy(process->name, "unnamed", 7);
        process->name[7] = '\0';
    }

    // Allocate stack (1 page)
    uint32_t stack_phys = alloc_phys_page();
    if (stack_phys == 0)
    {
        printk("Failed to allocate stack for process %u\n", process->pid);
        process->state = PROCESS_UNUSED;
        return NULL;
    }

    // Allocate heap (4 pages)
    uint32_t heap_phys = alloc_phys_page();
    if (heap_phys == 0)
    {
        printk("Failed to allocate heap for process %u\n", process->pid);
        free_phys_page(stack_phys);
        process->state = PROCESS_UNUSED;
        return NULL;
    }

    // Setup memory layout
    // Use identity-mapped region (0x0 - 0x2800000)
    // Start after 8MB to avoid kernel space
    process->memory.code_start = 0x00800000; // Code at 8MB
    process->memory.code_size = PAGE_SIZE;
    process->memory.data_start = 0x00900000; // Data at 9MB
    process->memory.data_size = PAGE_SIZE;
    process->memory.heap_start = 0x01000000; // Heap at 16MB
    process->memory.heap_size = USER_HEAP_SIZE;
    process->memory.heap_break = process->memory.heap_start;
    process->memory.stack_start = 0x02000000; // Stack at 32MB
    process->memory.stack_size = USER_STACK_SIZE;

    // Create page directory for this process
    process->memory.page_dir = create_page_directory();
    if (process->memory.page_dir == NULL)
    {
        kfree(process);
        return NULL;
    }

    // Map stack in process page directory
    if (!map_page_in_directory(process->memory.page_dir, process->memory.stack_start, stack_phys,
                               PAGE_PRESENT | PAGE_RW | PAGE_USER))
    {
        free_page_directory(process->memory.page_dir);
        kfree(process);
        return NULL;
    }

    // Map heap in process page directory
    if (!map_page_in_directory(process->memory.page_dir, process->memory.heap_start, heap_phys,
                               PAGE_PRESENT | PAGE_RW | PAGE_USER))
    {
        free_page_directory(process->memory.page_dir);
        kfree(process);
        return NULL;
    }

    // Initialize context for FIRST run
    // The context will be properly saved when the process yields or is preempted
    process->context.eip = (uint32_t)entry_point;
    process->context.esp = process->memory.stack_start + process->memory.stack_size - 16; // Leave space for alignment
    process->context.ebp = process->context.esp;
    process->context.eflags = 0x202;                           // Interrupts enabled (IF bit)
    process->context.cr3 = (uint32_t)process->memory.page_dir; // Use process page directory

    // Initialize general purpose registers to zero
    process->context.eax = 0;
    process->context.ebx = 0;
    process->context.ecx = 0;
    process->context.edx = 0;
    process->context.esi = 0;
    process->context.edi = 0;

    // Initialize signal info
    memset(&process->signals, 0, sizeof(SignalInfo));

    // Initialize IPC channels (socket communication helpers)
    for (uint32_t i = 0; i < 8; i++)
    {
        process->ipc_channels[i] = -1; // No channels initially
    }

    // No parent/children initially
    process->parent = NULL;
    process->children = NULL;
    process->sibling_next = NULL;
    process->exit_code = 0;
    process->cpu_time = 0;
    process->has_run = false;

    // Add to ready queue
    add_to_ready_queue(process);

    printk("Created process %u (%s) with UID %u\n", process->pid, process->name, process->uid);
    return process;
}

Process *process_fork(Process *parent)
{
    if (parent == NULL)
    {
        return NULL;
    }

    // Create new process
    Process *child = find_free_process_slot();
    if (child == NULL)
    {
        printk("Process table full\n");
        return NULL;
    }

    // Copy parent structure
    memcpy(child, parent, sizeof(Process));

    // Assign new PID
    child->pid = next_pid++;

    // Child has no children initially
    child->children = NULL;
    child->sibling_next = NULL;

    // Reset has_run flag (child hasn't run yet)
    child->has_run = false;

    // Set parent relationship
    child->parent = parent;

    // Add to parent's children list
    if (parent->children == NULL)
    {
        parent->children = child;
    }
    else
    {
        Process *sibling = parent->children;
        while (sibling->sibling_next != NULL)
        {
            sibling = sibling->sibling_next;
        }
        sibling->sibling_next = child;
    }

    // Copy memory (shallow copy for now, should implement COW)
    // TODO: Clone page directory when properly implemented
    if (!process_copy_memory(child, parent))
    {
        printk("Failed to copy memory for forked process\n");
        child->state = PROCESS_UNUSED;
        return NULL;
    }

    // Child returns 0, parent returns child PID
    child->context.eax = 0;
    child->state = PROCESS_READY;

    // Add to ready queue
    add_to_ready_queue(child);

    printk("Forked process %u from parent %u\n", child->pid, parent->pid);
    return child;
}

void process_exit(Process *process, int32_t exit_code)
{
    if (process == NULL)
    {
        return;
    }

    printk("Process %u exiting with code %d\n", process->pid, exit_code);

    // Set exit code and state
    process->exit_code = exit_code;
    process->state = PROCESS_ZOMBIE;

    // Remove from ready queue
    remove_from_ready_queue(process);

    // Clean up signal queue to prevent double free
    while (process->signals.queue_head != NULL)
    {
        SignalQueueEntry *entry = process->signals.queue_head;
        process->signals.queue_head = entry->next;
        kfree(entry);
    }
    process->signals.queue_tail = NULL;
    process->signals.pending_mask = 0;

    // Reparent children to init (PID 1) or idle (PID 0)
    if (process->children != NULL)
    {
        Process *init = process_get_by_pid(1);
        if (init == NULL)
        {
            init = idle_process;
        }

        Process *child = process->children;
        while (child != NULL)
        {
            Process *next = child->sibling_next;
            child->parent = init;
            child->sibling_next = init->children;
            init->children = child;
            child = next;
        }
        process->children = NULL;
    }

    // Send SIGCHLD to parent
    if (process->parent != NULL)
    {
        process_queue_signal(process->parent, SIGCHLD, NULL);
    }

    // Schedule next process
    process_schedule();
}

int32_t process_wait(Process *parent, int32_t pid, int32_t *exit_code)
{
    if (parent == NULL)
    {
        return -1;
    }

    // Find zombie child
    Process *child = parent->children;
    while (child != NULL)
    {
        if ((pid == -1 || (int32_t)child->pid == pid) && child->state == PROCESS_ZOMBIE)
        {
            // Found zombie child
            uint32_t child_pid = child->pid;
            if (exit_code != NULL)
            {
                *exit_code = child->exit_code;
            }

            // Remove from ready queue if still there (shouldn't be, but just in case)
            remove_from_ready_queue(child);

            // Remove from parent's children list
            if (parent->children == child)
            {
                parent->children = child->sibling_next;
            }
            else
            {
                Process *prev = parent->children;
                while (prev != NULL && prev->sibling_next != child)
                {
                    prev = prev->sibling_next;
                }
                if (prev != NULL)
                {
                    prev->sibling_next = child->sibling_next;
                }
            }

            // Clean up child resources before marking as unused
            cleanup_process(child);

            printk("Process %u reaped child %u\n", parent->pid, child_pid);
            return (int32_t)child_pid;
        }
        child = child->sibling_next;
    }

    // No zombie child found
    return -1;
}

Process *process_current(void)
{
    return current_process;
}

Process *process_get_by_pid(uint32_t pid)
{
    for (uint32_t i = 0; i < MAX_PROCESSES; i++)
    {
        if (process_table[i].state != PROCESS_UNUSED && process_table[i].pid == pid)
        {
            return &process_table[i];
        }
    }
    return NULL;
}

bool process_queue_signal(Process *process, uint32_t signal, interrupt_frame_t *frame)
{
    if (process == NULL || signal == 0 || signal >= MAX_SIGNAL_HANDLERS)
    {
        return false;
    }

    // Check if signal is blocked
    if (process->signals.blocked_mask & (1 << signal))
    {
        return false;
    }

    // Allocate signal queue entry
    SignalQueueEntry *entry = (SignalQueueEntry *)kmalloc(sizeof(SignalQueueEntry));
    if (entry == NULL)
    {
        printk("Failed to allocate signal queue entry\n");
        return false;
    }

    entry->signal = signal;
    if (frame != NULL)
    {
        memcpy(&entry->frame, frame, sizeof(interrupt_frame_t));
    }
    else
    {
        memset(&entry->frame, 0, sizeof(interrupt_frame_t));
    }
    entry->next = NULL;

    // Add to queue
    if (process->signals.queue_head == NULL)
    {
        process->signals.queue_head = entry;
        process->signals.queue_tail = entry;
    }
    else
    {
        process->signals.queue_tail->next = entry;
        process->signals.queue_tail = entry;
    }

    // Set pending bit
    process->signals.pending_mask |= (1 << signal);

    return true;
}

void process_deliver_signals(Process *process, interrupt_frame_t *frame)
{
    (void)frame;

    if (process == NULL || process->state == PROCESS_ZOMBIE || process->state == PROCESS_UNUSED)
    {
        return;
    }

    if (process->signals.queue_head == NULL)
    {
        return;
    }

    // Deliver signals from queue
    while (process->signals.queue_head != NULL)
    {
        SignalQueueEntry *entry = process->signals.queue_head;
        process->signals.queue_head = entry->next;

        if (process->signals.queue_head == NULL)
        {
            process->signals.queue_tail = NULL;
        }

        uint32_t signal = entry->signal;

        // Clear pending bit
        process->signals.pending_mask &= ~(1 << signal);

        // Get handler
        signal_handler_t handler = process->signals.handlers[signal];

        // Call handler if registered
        if (handler != NULL)
        {
            handler(signal, &entry->frame);
        }
        else
        {
            // Default signal handling
            if (signal == SIGKILL || signal == SIGTERM)
            {
                process_exit(process, -1);
            }
        }

        // Free entry
        kfree(entry);
    }
}

bool process_set_signal_handler(Process *process, uint32_t signal, signal_handler_t handler)
{
    if (process == NULL || signal == 0 || signal >= MAX_SIGNAL_HANDLERS)
    {
        return false;
    }

    // SIGKILL and SIGSTOP cannot be caught
    if (signal == SIGKILL || signal == SIGSTOP)
    {
        return false;
    }

    process->signals.handlers[signal] = handler;
    return true;
}

int32_t process_kill(int32_t pid, uint32_t signal)
{
    if (signal >= MAX_SIGNAL_HANDLERS)
    {
        return -1;
    }

    Process *target = process_get_by_pid(pid);
    if (target == NULL)
    {
        return -1;
    }

    if (!process_queue_signal(target, signal, NULL))
    {
        return -1;
    }

    return 0;
}

uint32_t process_getuid(Process *process)
{
    if (process == NULL)
    {
        return 0;
    }
    return process->uid;
}

void *process_mmap(Process *process, uint32_t size)
{
    if (process == NULL || size == 0)
    {
        return NULL;
    }

    // Align size to page boundary
    size = (size + PAGE_SIZE - 1) & ~(PAGE_SIZE - 1);

    // Allocate physical pages
    uint32_t num_pages = size / PAGE_SIZE;
    uint32_t virt_addr = process->memory.heap_break;

    for (uint32_t i = 0; i < num_pages; i++)
    {
        uint32_t phys = alloc_phys_page();
        if (phys == 0)
        {
            // Allocation failed, rollback
            for (uint32_t j = 0; j < i; j++)
            {
                unmap_page(virt_addr + j * PAGE_SIZE);
            }
            return NULL;
        }
        map_page(virt_addr + i * PAGE_SIZE, phys, PAGE_PRESENT | PAGE_RW | PAGE_USER);
    }

    // Update heap break
    process->memory.heap_break += size;
    process->memory.heap_size += size;

    return (void *)virt_addr;
}

int32_t process_munmap(Process *process, void *addr, uint32_t size)
{
    if (process == NULL || addr == NULL || size == 0)
    {
        return -1;
    }

    // Align size to page boundary
    size = (size + PAGE_SIZE - 1) & ~(PAGE_SIZE - 1);

    uint32_t virt_addr = (uint32_t)addr;
    uint32_t num_pages = size / PAGE_SIZE;

    for (uint32_t i = 0; i < num_pages; i++)
    {
        unmap_page(virt_addr + i * PAGE_SIZE);
    }

    return 0;
}

bool process_copy_memory(Process *dest, Process *src)
{
    if (dest == NULL || src == NULL)
    {
        return false;
    }

    // Clone the page directory from parent
    dest->memory.page_dir = clone_page_directory(src->memory.page_dir);
    if (dest->memory.page_dir == NULL)
    {
        printk("[PROCESS] Failed to clone page directory for PID %u\n", dest->pid);
        return false;
    }

    // Copy memory layout
    dest->memory.code_start = src->memory.code_start;
    dest->memory.code_size = src->memory.code_size;
    dest->memory.data_start = src->memory.data_start;
    dest->memory.data_size = src->memory.data_size;
    dest->memory.heap_start = src->memory.heap_start;
    dest->memory.heap_size = src->memory.heap_size;
    dest->memory.heap_break = src->memory.heap_break;
    dest->memory.stack_start = src->memory.stack_start;
    dest->memory.stack_size = src->memory.stack_size;

    // Update CR3 in context
    dest->context.cr3 = (uint32_t)dest->memory.page_dir;

    return true;
}

int32_t exec_fn(uint32_t addr, void (*function)(void), uint32_t size)
{
    (void)addr;
    (void)size;

    if (function == NULL)
    {
        return -1;
    }

    // Create process
    Process *process = process_create(function, "exec_fn", 0);
    if (process == NULL)
    {
        return -1;
    }

    return process->pid;
}

void process_schedule(void)
{
    // Simple round-robin scheduler
    if (ready_queue_head == NULL)
    {
        // No process ready, continue with current or switch to idle
        if (current_process == NULL || current_process->state != PROCESS_RUNNING)
        {
            current_process = idle_process;
            if (idle_process != NULL)
            {
                idle_process->state = PROCESS_RUNNING;
            }
        }
        return;
    }

    // Get next process from queue
    Process *next = ready_queue_head;
    remove_from_ready_queue(next);

    // If current process is still running and not the idle process, put it back in queue
    if (current_process != NULL && current_process != idle_process && current_process->state == PROCESS_RUNNING)
    {
        current_process->state = PROCESS_READY;
        add_to_ready_queue(current_process);
    }

    // Set next process as running
    next->state = PROCESS_RUNNING;

    // Switch to next process with full context switching
    Process *prev = current_process;
    current_process = next;

    if (prev != next)
    {
        process_switch(prev, next);
    }
}

void process_switch(Process *prev, Process *next)
{
    if (next == NULL)
    {
        return;
    }

    // Update current process pointer
    current_process = next;

    // Check if this is the first time this process runs
    if (!next->has_run)
    {
        // First time running this process - use special first_run function
        // This function doesn't return (it jumps directly to the process)
        // printk("[PROCESS] First run of process %u (%s)\n", next->pid, next->name);
        next->has_run = true;
        process_first_run(next);
        // Never reached
    }
    else
    {
        // Normal context switch for already-running process
        process_switch_context(prev, next);
    }
}
