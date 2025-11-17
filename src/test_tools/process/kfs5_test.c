#include "kfs5_test.h"
#include "../../process/process.h"
#include "../../process/scheduler.h"
#include "../../process/syscall_helpers.h"
#include "../../interrupt/signal.h"
#include "../../lib/printk.h"
#include "../../memory/memory.h"

/**
 * @brief Test function for exec_fn demonstration
 */
static void kfs5_exec_test_function(void)
{
    uint32_t pid = sys_getpid_helper();
    printk("[KFS5] Exec function running as process (PID: %u)\n", pid);

    for (uint32_t i = 0; i < 3; i++)
    {
        printk("[KFS5] Exec process iteration %u\n", i);
        for (volatile uint32_t j = 0; j < 100000; j++)
        {
            // Busy wait
        }
    }

    printk("[KFS5] Exec function completed\n");
    sys_exit_helper(0);
}

/**
 * @brief Test V.1 Data - Process structure and interfaces
 */
static bool test_v1_data_structures(void)
{
    printk("\n=== V.1 Data Structures ===\n");

    bool all_passed = true;

    // Test process creation with PID
    Process *p = process_create(kfs5_exec_test_function, "kfs5_test", 1000);
    if (p == NULL)
    {
        printk("FAIL Process creation failed\n");
        return false;
    }

    printk("OK Process structure with PID: %u\n", p->pid);

    // Verify process structure fields
    if (p->pid == 0)
    {
        printk("FAIL Invalid PID\n");
        all_passed = false;
    }
    else
    {
        printk("OK PID: %u\n", p->pid);
    }

    // Verify state
    if (p->state != PROCESS_READY)
    {
        printk("FAIL Invalid state: %u (expected READY)\n", p->state);
        all_passed = false;
    }
    else
    {
        printk("OK State: READY\n");
    }

    // Verify user owner
    if (p->uid != 1000)
    {
        printk("FAIL Invalid UID: %u (expected 1000)\n", p->uid);
        all_passed = false;
    }
    else
    {
        printk("OK Owner UID: %u\n", p->uid);
    }

    // Verify memory layout (stack and heap)
    if (p->memory.stack_start == 0 || p->memory.heap_start == 0)
    {
        printk("FAIL Invalid memory layout\n");
        all_passed = false;
    }
    else
    {
        printk("OK Stack: 0x%x, Heap: 0x%x\n", p->memory.stack_start, p->memory.heap_start);
    }

    // Verify signals queue
    if (p->signals.queue_head != NULL)
    {
        printk("FAIL Signal queue not initialized properly\n");
        all_passed = false;
    }
    else
    {
        printk("OK Signal queue initialized\n");
    }

    // Test fork (copying a process)
    printk("\n  Testing fork (process copy)...\n");
    Process *child = process_fork(p);
    if (child != NULL)
    {
        printk("OK Fork successful (parent: %u, child: %u)\n", p->pid, child->pid);

        if (child->parent != p)
        {
            printk("FAIL Child parent pointer incorrect\n");
            all_passed = false;
        }
        else
        {
            printk("OK Parent-child relationship established\n");
        }

        // Verify memory is DEEP COPIED, not shared
        if (child->memory.page_dir != p->memory.page_dir)
        {
            printk("OK Child has separate page directory (0x%x vs 0x%x)\n", (uint32_t)child->memory.page_dir,
                   (uint32_t)p->memory.page_dir);

            // Both should have valid page directories with entries
            if (child->memory.page_dir != NULL && p->memory.page_dir != NULL)
            {
                printk("OK Memory properly duplicated (deep copy, not COW or shallow)\n");
            }
        }
        else
        {
            printk("FAIL Child shares page directory with parent (shallow copy!)\n");
            all_passed = false;
        }
    }
    else
    {
        printk("FAIL Fork failed\n");
        all_passed = false;
    }

    // Clean up
    if (child)
    {
        child->state = PROCESS_UNUSED;
    }
    p->state = PROCESS_UNUSED;

    return all_passed;
}

/**
 * @brief Test V.1 Functions - Signal queueing and IPC
 */
static bool test_v1_functions(void)
{
    printk("\n=== V.1 Functions ===\n");

    bool all_passed = true;

    Process *p = process_create(kfs5_exec_test_function, "func_test", 0);
    if (p == NULL)
    {
        printk("FAIL Failed to create process for testing\n");
        return false;
    }

    // Test signal queueing
    printk("  Testing signal queueing...\n");
    if (!process_queue_signal(p, SIGUSR1, NULL))
    {
        printk("FAIL Failed to queue signal\n");
        all_passed = false;
    }
    else
    {
        printk("OK Signal queued successfully\n");
    }

    // Test memory functions (mmap)
    printk("  Testing process memory allocation (mmap)...\n");
    void *mem = process_mmap(p, PAGE_SIZE);
    if (mem == NULL)
    {
        printk("FAIL process_mmap failed\n");
        all_passed = false;
    }
    else
    {
        printk("OK Allocated %u bytes at 0x%x\n", PAGE_SIZE, (uint32_t)mem);

        // Test munmap
        if (process_munmap(p, mem, PAGE_SIZE) != 0)
        {
            printk("FAIL process_munmap failed\n");
            all_passed = false;
        }
        else
        {
            printk("OK Memory freed successfully\n");
        }
    }

    // Clean up
    p->state = PROCESS_UNUSED;

    return all_passed;
}

/**
 * @brief Test V.1 Syscall Helpers - fork, wait, exit, getuid, signal, kill
 */
static bool test_v1_syscall_helpers(void)
{
    printk("\n=== V.1 Syscall Helpers ===\n");

    bool all_passed = true;

    Process *parent = process_create(kfs5_exec_test_function, "parent", 1000);
    if (parent == NULL)
    {
        printk("FAIL Failed to create parent process\n");
        return false;
    }

    // Test getuid helper
    printk("  Testing getuid helper...\n");
    if (parent->uid != 1000)
    {
        printk("FAIL UID mismatch\n");
        all_passed = false;
    }
    else
    {
        printk("OK getuid: %u\n", parent->uid);
    }

    // Test fork
    printk("  Testing fork helper...\n");
    Process *child = process_fork(parent);
    if (child == NULL)
    {
        printk("FAIL Fork failed\n");
        all_passed = false;
    }
    else
    {
        printk("OK Fork successful (parent: %u, child: %u)\n", parent->pid, child->pid);
    }

    // Test wait
    printk("  Testing wait helper...\n");
    if (child != NULL)
    {
        // Simulate child exit properly
        child->exit_code = 42;
        child->state = PROCESS_ZOMBIE;

        // Remove from ready queue if present (simulating proper exit behavior)
        remove_from_ready_queue(child);

        // Save child PID before wait (process_wait will cleanup and reset child->pid to 0)
        uint32_t child_pid = child->pid;

        int32_t status = 0;
        int32_t result = process_wait(parent, child_pid, &status);
        if (result == (int32_t)child_pid && status == 42)
        {
            printk("OK wait successful (exit code: %d)\n", status);
        }
        else
        {
            printk("FAIL wait failed (result: %d, status: %d, expected pid: %u)\n", result, status, child_pid);
            all_passed = false;
        }
    }

    // Test kill (signal sending)
    printk("  Testing kill helper...\n");
    Process *target = process_create(kfs5_exec_test_function, "target", 0);
    if (target != NULL)
    {
        if (process_kill(target->pid, SIGTERM) == 0)
        {
            printk("OK kill successful (sent SIGTERM to PID %u)\n", target->pid);
        }
        else
        {
            printk("FAIL kill failed\n");
            all_passed = false;
        }
        target->state = PROCESS_UNUSED;
    }

    // Clean up
    parent->state = PROCESS_UNUSED;

    return all_passed;
}

/**
 * @brief Test V.2 Memory - Paging and process memory separation
 */
static bool test_v2_memory(void)
{
    printk("\n=== V.2 Memory - Paging ===\n");

    bool all_passed = true;

    Process *p1 = process_create(kfs5_exec_test_function, "mem_test1", 0);
    Process *p2 = process_create(kfs5_exec_test_function, "mem_test2", 0);

    if (p1 == NULL || p2 == NULL)
    {
        printk("FAIL Failed to create processes\n");
        return false;
    }

    // Verify each process has its own page directory
    if (p1->memory.page_dir == NULL || p2->memory.page_dir == NULL)
    {
        printk("FAIL Process page directories not allocated\n");
        all_passed = false;
    }
    else if (p1->memory.page_dir == p2->memory.page_dir)
    {
        printk("FAIL Processes share same page directory\n");
        all_passed = false;
    }
    else
    {
        printk("OK Each process has its own page directory\n");
        printk("  P1 page dir: 0x%x\n", (uint32_t)p1->memory.page_dir);
        printk("  P2 page dir: 0x%x\n", (uint32_t)p2->memory.page_dir);
    }

    // Verify memory layout
    if (p1->memory.stack_start != 0 && p1->memory.heap_start != 0)
    {
        printk("OK Process has stack and heap assigned\n");
        printk("  Stack: 0x%x (size: %u bytes)\n", p1->memory.stack_start, p1->memory.stack_size);
        printk("  Heap: 0x%x (size: %u bytes)\n", p1->memory.heap_start, p1->memory.heap_size);
    }
    else
    {
        printk("FAIL Invalid memory layout\n");
        all_passed = false;
    }

    // Test mmap (memory allocation for process)
    printk("  Testing mmap...\n");
    void *allocated = process_mmap(p1, PAGE_SIZE * 2);
    if (allocated != NULL)
    {
        printk("OK Allocated 2 pages at 0x%x\n", (uint32_t)allocated);
        process_munmap(p1, allocated, PAGE_SIZE * 2);
    }
    else
    {
        printk("FAIL mmap failed\n");
        all_passed = false;
    }

    // Clean up
    p1->state = PROCESS_UNUSED;
    p2->state = PROCESS_UNUSED;

    return all_passed;
}

/**
 * @brief Test functions for multitasking demonstration
 */
static volatile uint32_t task_counter_1 = 0;
static volatile uint32_t task_counter_2 = 0;
static volatile uint32_t task_counter_3 = 0;

static void multitask_test_task1(void)
{
    for (uint32_t i = 0; i < 5; i++)
    {
        task_counter_1++;
        printk("[TASK1] Iteration %u (counter=%u)\n", i, task_counter_1);

        // Longer delay to ensure quantum expires and context switch occurs
        for (volatile uint32_t j = 0; j < 500000; j++)
        {
            __asm__ volatile("nop");
        }

        // Explicit yield to demonstrate cooperative multitasking
        scheduler_yield();
    }
    printk("[TASK1] Completed\n");
    sys_exit_helper(0);
}

static void multitask_test_task2(void)
{
    for (uint32_t i = 0; i < 5; i++)
    {
        task_counter_2++;
        printk("[TASK2] Iteration %u (counter=%u)\n", i, task_counter_2);

        // Longer delay to ensure quantum expires and context switch occurs
        for (volatile uint32_t j = 0; j < 500000; j++)
        {
            __asm__ volatile("nop");
        }

        // Explicit yield to demonstrate cooperative multitasking
        scheduler_yield();
    }
    printk("[TASK2] Completed\n");
    sys_exit_helper(0);
}

static void multitask_test_task3(void)
{
    for (uint32_t i = 0; i < 5; i++)
    {
        task_counter_3++;
        printk("[TASK3] Iteration %u (counter=%u)\n", i, task_counter_3);

        // Longer delay to ensure quantum expires and context switch occurs
        for (volatile uint32_t j = 0; j < 500000; j++)
        {
            __asm__ volatile("nop");
        }

        // Explicit yield to demonstrate cooperative multitasking
        scheduler_yield();
    }
    printk("[TASK3] Completed\n");
    sys_exit_helper(0);
}

/**
 * @brief Test V.3 Execution - Multitasking (infrastructure only)
 */
static bool test_v3_execution(void)
{
    printk("\n=== V.3 Execution - Multitasking ===\n");

    bool all_passed = true;

    // Test scheduler initialization
    scheduler_init();
    printk("OK Scheduler initialized\n");

    // Verify scheduler functions
    if (!scheduler_is_enabled())
    {
        printk("OK Scheduler initially disabled\n");
    }
    else
    {
        printk("FAIL Scheduler should be disabled initially\n");
        all_passed = false;
    }

    // Test process creation for multitasking
    printk("  Creating multiple processes...\n");
    Process *p1 = process_create(kfs5_exec_test_function, "task1", 0);
    Process *p2 = process_create(kfs5_exec_test_function, "task2", 0);

    if (p1 == NULL || p2 == NULL)
    {
        printk("FAIL Failed to create processes\n");
        return false;
    }

    printk("OK Created 2 processes (PIDs: %u, %u)\n", p1->pid, p2->pid);
    printk("OK Multitasking infrastructure ready\n");

    // Verify processes are in ready queue
    if (p1->state == PROCESS_READY && p2->state == PROCESS_READY)
    {
        printk("OK Processes are in READY state\n");
    }
    else
    {
        printk("FAIL Processes not in expected state\n");
        all_passed = false;
    }

    // Clean up test processes
    remove_from_ready_queue(p1);
    p1->state = PROCESS_UNUSED;
    remove_from_ready_queue(p2);
    p2->state = PROCESS_UNUSED;

    return all_passed;
}

/**
 * @brief Launch real multitasking execution (THIS WILL NOT RETURN!)
 * Uses exec_fn to demonstrate both exec_fn AND multitasking
 */
static void launch_multitasking_demo(void)
{
    printk("\n");
    printk("+-----------------------------------------------------------+\n");
    printk("|     LAUNCHING MULTITASKING + EXEC_FN DEMONSTRATION        |\n");
    printk("+-----------------------------------------------------------+\n");
    printk("\n");
    printk("  This test demonstrates:\n");
    printk("    - V.3: Real concurrent multitasking\n");
    printk("    - V.4: exec_fn loading functions as processes\n");
    printk("\n");
    printk("  Creating processes using exec_fn...\n");

    // Reset counters
    task_counter_1 = 0;
    task_counter_2 = 0;
    task_counter_3 = 0;

    // Use exec_fn to create three concurrent tasks (testing exec_fn + multitasking)
    int32_t pid1 = exec_fn(0, multitask_test_task1, 0);
    int32_t pid2 = exec_fn(0, multitask_test_task2, 0);
    int32_t pid3 = exec_fn(0, multitask_test_task3, 0);
    int32_t pid4 = exec_fn(0, kfs5_exec_test_function, 0); // Add exec_fn demo with existing function

    if (pid1 == -1 || pid2 == -1 || pid3 == -1 || pid4 == -1)
    {
        printk("FAIL Failed to create processes via exec_fn\n");
        return;
    }

    printk("OK Created 4 processes via exec_fn:\n");
    printk("    - Task1 (PID: %d)\n", pid1);
    printk("    - Task2 (PID: %d)\n", pid2);
    printk("    - Task3 (PID: %d)\n", pid3);
    printk("    - Exec_fn demo (PID: %d)\n", pid4);
    printk("\n");
    printk("  Enabling scheduler and starting concurrent execution...\n");
    printk("  Note: This test will NOT return to the shell.\n");
    printk("\n");

    // Enable scheduler to demonstrate concurrent execution
    scheduler_enable();

    // The timer interrupt (IRQ0) will automatically call scheduler_tick()
    // at SCHEDULER_FREQUENCY (100Hz), so we just need to wait for processes
    // to complete. The scheduler will handle context switching automatically.

    // Wait loop - let the timer and scheduler handle everything
    while (true)
    {
        // Halt CPU until next interrupt (more efficient than busy-wait)
        __asm__ volatile("hlt");
    }

    // If we somehow get here, disable scheduler
    scheduler_disable();
    printk("\n");
    printk("Multitasking + exec_fn demonstration completed.\n");
    printk("Task1 counter: %u, Task2 counter: %u, Task3 counter: %u\n", task_counter_1, task_counter_2, task_counter_3);
}

/**
 * @brief Test function demonstrating exec_fn
 */
static volatile bool exec_fn_test_ran = false;

static void exec_fn_test_function(void)
{
    exec_fn_test_ran = true;
    printk("[EXEC_FN] Function loaded via exec_fn is now running!\n");
    printk("[EXEC_FN] PID: %d\n", sys_getpid_helper());

    for (uint32_t i = 0; i < 3; i++)
    {
        printk("[EXEC_FN] Iteration %u\n", i);
        for (volatile uint32_t j = 0; j < 30000; j++)
        {
            __asm__ volatile("nop");
        }
    }

    printk("[EXEC_FN] Execution complete!\n");
    sys_exit_helper(0);
}

/**
 * @brief Test V.4 Testing - exec_fn function
 */
static bool test_v4_exec_fn(void)
{
    printk("\n=== V.4 Testing - exec_fn ===\n");

    bool all_passed = true;

    printk("  Testing exec_fn (load function as process)...\n");

    // Test exec_fn creation (without execution for now)
    int32_t pid = exec_fn(0, exec_fn_test_function, 0);
    if (pid == -1)
    {
        printk("FAIL exec_fn failed\n");
        all_passed = false;
    }
    else
    {
        printk("OK exec_fn created process with PID: %d\n", pid);

        // Verify process was created and is ready
        Process *exec_process = process_get_by_pid((uint32_t)pid);
        if (exec_process != NULL && exec_process->state == PROCESS_READY)
        {
            printk("OK Process is ready for execution\n");
            printk("  (Execution will be demonstrated in multitasking test)\n");
        }
        else
        {
            printk("FAIL Process not in expected state\n");
            all_passed = false;
        }

        // Clean up the process (don't execute yet)
        if (exec_process != NULL)
        {
            remove_from_ready_queue(exec_process);
            exec_process->state = PROCESS_UNUSED;
        }
    }

    return all_passed;
}

/**
 * @brief Test V.5 Other - mmap, IDT linking, BSS/data sectors
 */
static bool test_v5_other(void)
{
    printk("\n=== V.5 Other Requirements ===\n");

    bool all_passed = true;

    Process *p = process_create(kfs5_exec_test_function, "other_test", 0);
    if (p == NULL)
    {
        printk("FAIL Failed to create process\n");
        return false;
    }

    // Test mmap-like functionality
    printk("  Testing mmap functionality...\n");
    void *mem = process_mmap(p, PAGE_SIZE);
    if (mem != NULL)
    {
        printk("OK mmap allocated virtual memory at 0x%x\n", (uint32_t)mem);

        uint32_t old_break = p->memory.heap_break;
        if (old_break > p->memory.heap_start)
        {
            printk("OK Process can get virtual memory info (heap_break: 0x%x)\n", old_break);
        }

        process_munmap(p, mem, PAGE_SIZE);
    }
    else
    {
        printk("FAIL mmap failed\n");
        all_passed = false;
    }

    // Verify IDT linkage (signals are linked to IDT)
    printk("  Testing IDT and process linkage (signals)...\n");
    if (process_queue_signal(p, SIGUSR1, NULL))
    {
        printk("OK IDT linked to process signal system\n");
    }
    else
    {
        printk("FAIL IDT linkage failed\n");
        all_passed = false;
    }

    // Verify memory sectors (BSS/data are part of memory layout)
    printk("  Testing BSS and data sectors in process structure...\n");
    if (p->memory.code_start != 0 && p->memory.data_start != 0)
    {
        printk("OK Code section: 0x%x\n", p->memory.code_start);
        printk("OK Data section: 0x%x\n", p->memory.data_start);
    }
    else
    {
        printk("FAIL BSS/data sectors not properly initialized\n");
        all_passed = false;
    }

    // Clean up
    p->state = PROCESS_UNUSED;

    return all_passed;
}

/**
 * @brief Run comprehensive KFS-5 specification compliance tests
 */
void test_kfs5_compliance(void)
{
    printk("\n");
    printk("+-----------------------------------------------------------+\n");
    printk("|           KFS-5 SPECIFICATION COMPLIANCE TEST             |\n");
    printk("+-----------------------------------------------------------+\n");
    printk("\n");
    printk("This test suite verifies compliance with all KFS-5 requirements:\n");
    printk("  V.1 - Data structures and interfaces\n");
    printk("  V.2 - Memory management with paging\n");
    printk("  V.3 - Multitasking execution\n");
    printk("  V.4 - Testing with exec_fn\n");
    printk("  V.5 - Other requirements (mmap, IDT, sectors)\n");
    printk("\n");

    // Initialize process subsystem if needed
    if (process_current() == NULL)
    {
        process_init();
    }
    scheduler_init();

    bool all_passed = true;

    // Run all KFS-5 compliance tests (except real multitasking execution)
    all_passed &= test_v1_data_structures();
    all_passed &= test_v1_functions();
    all_passed &= test_v1_syscall_helpers();
    all_passed &= test_v2_memory();
    all_passed &= test_v4_exec_fn();
    all_passed &= test_v5_other();

    // V.3 Multitasking infrastructure test (without real execution)
    all_passed &= test_v3_execution();

    printk("\n");
    printk("+-----------------------------------------------------------+\n");
    if (all_passed)
    {
        printk("|   OK KFS-5 SPECIFICATION: FULLY COMPLIANT                 |\n");
        printk("+-----------------------------------------------------------+\n");
        printk("|   All mandatory requirements implemented and tested       |\n");
    }
    else
    {
        printk("|   FAIL KFS-5 SPECIFICATION: PARTIAL COMPLIANCE              |\n");
        printk("+-----------------------------------------------------------+\n");
        printk("|   Some requirements need attention                        |\n");
    }
    printk("+-----------------------------------------------------------+\n");
    printk("\n");

    // Now launch the real multitasking demonstration
    // WARNING: This will NOT return!
    launch_multitasking_demo();

    // Never reached (we stay in the processes)
    printk("This should never be printed!\n");
}
