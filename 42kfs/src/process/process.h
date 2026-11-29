#pragma once

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "../memory/memory.h"
#include "../interrupt/signal.h"
#include "../interrupt/idt.h"

/**
 * @brief Maximum number of processes
 */
#define MAX_PROCESSES 256

/**
 * @brief Default user stack size (1 page = 4KB)
 */
#define USER_STACK_SIZE PAGE_SIZE

/**
 * @brief Default user heap size (4 pages = 16KB)
 */
#define USER_HEAP_SIZE (PAGE_SIZE * 4)

/**
 * @brief Process memory layout (identity-mapped region 0x0 - 0x2800000)
 * Code:  0x00800000 (8 MB)
 * Data:  0x00900000 (9 MB)
 * Heap:  0x01000000 (16 MB, expandable)
 * Stack: 0x02000000 (32 MB)
 */

/**
 * @brief Process states
 */
typedef enum ProcessState
{
    PROCESS_UNUSED = 0,  ///< Process slot is free
    PROCESS_READY = 1,   ///< Process is ready to run
    PROCESS_RUNNING = 2, ///< Process is currently running
    PROCESS_BLOCKED = 3, ///< Process is waiting (sleep, I/O, etc.)
    PROCESS_ZOMBIE = 4,  ///< Process has exited but not yet reaped
    PROCESS_THREAD = 5   ///< Process is a thread
} ProcessState;

/**
 * @brief Process context for task switching
 */
typedef struct ProcessContext
{
    uint32_t eip; ///< Instruction pointer
    uint32_t esp; ///< Stack pointer
    uint32_t ebp; ///< Base pointer
    uint32_t eax; ///< General purpose registers
    uint32_t ebx;
    uint32_t ecx;
    uint32_t edx;
    uint32_t esi;
    uint32_t edi;
    uint32_t eflags; ///< Flags register
    uint32_t cr3;    ///< Page directory base register
} ProcessContext;

/**
 * @brief Process memory layout
 */
typedef struct ProcessMemory
{
    uint32_t stack_start;    ///< Virtual address of stack start
    uint32_t stack_size;     ///< Size of stack in bytes
    uint32_t heap_start;     ///< Virtual address of heap start
    uint32_t heap_size;      ///< Size of heap in bytes
    uint32_t heap_break;     ///< Current heap break (for sbrk/brk)
    uint32_t code_start;     ///< Virtual address of code segment
    uint32_t code_size;      ///< Size of code in bytes
    uint32_t data_start;     ///< Virtual address of data segment (BSS + data)
    uint32_t data_size;      ///< Size of data in bytes
    PageDirectory *page_dir; ///< Process page directory
} ProcessMemory;

/**
 * @brief Signal queue entry for deferred signal delivery
 */
typedef struct SignalQueueEntry
{
    uint32_t signal;               ///< Signal number
    interrupt_frame_t frame;       ///< Saved interrupt frame
    struct SignalQueueEntry *next; ///< Next signal in queue
} SignalQueueEntry;

/**
 * @brief Signal information for a process
 */
typedef struct SignalInfo
{
    signal_handler_t handlers[MAX_SIGNAL_HANDLERS]; ///< Signal handlers
    SignalQueueEntry *queue_head;                   ///< Head of signal queue
    SignalQueueEntry *queue_tail;                   ///< Tail of signal queue
    uint32_t pending_mask;                          ///< Bitmask of pending signals
    uint32_t blocked_mask;                          ///< Bitmask of blocked signals
} SignalInfo;

/**
 * @brief Process Control Block (PCB)
 */
typedef struct Process
{
    uint32_t pid;                 ///< Process ID (unique identifier)
    ProcessState state;           ///< Current process state
    uint32_t uid;                 ///< User ID (owner)
    uint32_t priority;            ///< Scheduling priority (0 = highest)
    ProcessContext context;       ///< Saved context for task switching
    ProcessMemory memory;         ///< Memory layout and page directory
    SignalInfo signals;           ///< Signal handlers and queue
    struct Process *parent;       ///< Pointer to parent process
    struct Process *children;     ///< Linked list of children
    struct Process *sibling_next; ///< Next sibling in parent's children list
    int32_t exit_code;            ///< Exit code (for zombie processes)
    uint32_t cpu_time;            ///< CPU time consumed (in ticks)
    bool has_run;                 ///< True if process has been executed at least once
    int32_t ipc_channels[8];      ///< IPC channel IDs (helper for socket communication)
    char name[32];                ///< Process name for debugging
} Process;

/**
 * @brief Initialize the process subsystem
 */
void process_init(void);

/**
 * @brief Create a new process
 * @param entry_point Entry point function for the process
 * @param name Name of the process (for debugging)
 * @param uid User ID of process owner
 * @return Pointer to the created process, or NULL on failure
 */
Process *process_create(void (*entry_point)(void), const char *name, uint32_t uid);

/**
 * @brief Fork current process (create a copy)
 * @param parent Parent process to fork
 * @return Pointer to child process on success, NULL on failure
 * @note In parent: returns child process pointer. In child: returns NULL.
 */
Process *process_fork(Process *parent);

/**
 * @brief Exit current process with given exit code
 * @param process Process to exit
 * @param exit_code Exit code to set
 */
void process_exit(Process *process, int32_t exit_code);

/**
 * @brief Wait for a child process to exit
 * @param parent Parent process waiting
 * @param pid PID of child to wait for (-1 for any child)
 * @param exit_code Pointer to store exit code (can be NULL)
 * @return PID of exited child on success, -1 on failure
 */
int32_t process_wait(Process *parent, int32_t pid, int32_t *exit_code);

/**
 * @brief Get current running process
 * @return Pointer to current process
 */
Process *process_current(void);

/**
 * @brief Get process by PID
 * @param pid Process ID
 * @return Pointer to process, or NULL if not found
 */
Process *process_get_by_pid(uint32_t pid);

/**
 * @brief Queue a signal for delivery to a process
 * @param process Target process
 * @param signal Signal number
 * @param frame Current interrupt frame (can be NULL)
 * @return true on success, false on failure
 */
bool process_queue_signal(Process *process, uint32_t signal, interrupt_frame_t *frame);

/**
 * @brief Deliver pending signals to current process
 * @param process Process to deliver signals to
 * @param frame Current interrupt frame
 */
void process_deliver_signals(Process *process, interrupt_frame_t *frame);

/**
 * @brief Set signal handler for a process
 * @param process Process to set handler for
 * @param signal Signal number
 * @param handler Handler function
 * @return true on success, false on failure
 */
bool process_set_signal_handler(Process *process, uint32_t signal, signal_handler_t handler);

/**
 * @brief Send a signal to a process (kill syscall helper)
 * @param pid Target process ID
 * @param signal Signal number
 * @return 0 on success, -1 on failure
 */
int32_t process_kill(int32_t pid, uint32_t signal);

/**
 * @brief Get user ID of a process (getuid syscall helper)
 * @param process Process to query
 * @return User ID
 */
uint32_t process_getuid(Process *process);

/**
 * @brief Allocate memory for process (mmap-like functionality)
 * @param process Process to allocate memory for
 * @param size Size in bytes
 * @return Virtual address on success, NULL on failure
 */
void *process_mmap(Process *process, uint32_t size);

/**
 * @brief Free memory allocated for process
 * @param process Process to free memory from
 * @param addr Virtual address to free
 * @param size Size in bytes
 * @return 0 on success, -1 on failure
 */
int32_t process_munmap(Process *process, void *addr, uint32_t size);

/**
 * @brief Copy process memory (used in fork)
 * @param dest Destination process
 * @param src Source process
 * @return true on success, false on failure
 */
bool process_copy_memory(Process *dest, Process *src);

/**
 * @brief Execute a function as a new process
 * @param addr Address of the function
 * @param function Function pointer
 * @param size Size of function code
 * @return PID of created process, or -1 on failure
 * @note This is for testing purposes as per project requirements
 */
int32_t exec_fn(uint32_t addr, void (*function)(void), uint32_t size);

/**
 * @brief Schedule next process to run (context switch)
 */
void process_schedule(void);

/**
 * @brief Switch to another process (low-level context switch)
 * @param prev Previous process
 * @param next Next process
 */
void process_switch(Process *prev, Process *next);

/**
 * @brief Remove process from ready queue (for testing and internal use)
 * @param process Process to remove
 */
void remove_from_ready_queue(Process *process);
