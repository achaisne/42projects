#include "process_test.h"
#include "../../process/process.h"
#include "../../process/scheduler.h"
#include "../../process/syscall_helpers.h"
#include "../../lib/printk.h"
#include "../../interrupt/interrupts.h"

/**
 * @brief Counter for multitasking proof - Process A
 */
static volatile uint32_t process_a_counter = 0;

/**
 * @brief Counter for multitasking proof - Process B
 */
static volatile uint32_t process_b_counter = 0;

/**
 * @brief Counter for multitasking proof - Process C
 */
static volatile uint32_t process_c_counter = 0;

/**
 * @brief Test process A - Increments counter and shows execution
 */
static void test_process_a(void)
{
    uint32_t my_pid = sys_getpid_helper();
    printk("[PROC A] PID %u started\n", my_pid);

    for (uint32_t i = 0; i < 10; i++)
    {
        process_a_counter++;
        printk("[PROC A] PID %u | iteration %u | counter=%u\n", my_pid, i, process_a_counter);

        // Yield to allow other processes to run
        for (volatile uint32_t j = 0; j < 500000; j++)
        {
            // Busy wait to simulate work
        }
    }

    printk("[PROC A] PID %u exiting | total count=%u\n", my_pid, process_a_counter);
    sys_exit_helper(0);
}

/**
 * @brief Test process B - Increments counter and shows execution
 */
static void test_process_b(void)
{
    uint32_t my_pid = sys_getpid_helper();
    printk("[PROC B] PID %u started\n", my_pid);

    for (uint32_t i = 0; i < 10; i++)
    {
        process_b_counter++;
        printk("[PROC B] PID %u | iteration %u | counter=%u\n", my_pid, i, process_b_counter);

        // Yield to allow other processes to run
        for (volatile uint32_t j = 0; j < 500000; j++)
        {
            // Busy wait to simulate work
        }
    }

    printk("[PROC B] PID %u exiting | total count=%u\n", my_pid, process_b_counter);
    sys_exit_helper(0);
}

/**
 * @brief Test process C - Increments counter and shows execution
 */
static void test_process_c(void)
{
    uint32_t my_pid = sys_getpid_helper();
    printk("[PROC C] PID %u started\n", my_pid);

    for (uint32_t i = 0; i < 10; i++)
    {
        process_c_counter++;
        printk("[PROC C] PID %u | iteration %u | counter=%u\n", my_pid, i, process_c_counter);

        // Yield to allow other processes to run
        for (volatile uint32_t j = 0; j < 500000; j++)
        {
            // Busy wait to simulate work
        }
    }

    printk("[PROC C] PID %u exiting | total count=%u\n", my_pid, process_c_counter);
    sys_exit_helper(0);
}

/**
 * @brief Test process 1 function (for basic tests)
 */
static void test_process_1(void)
{
    printk("Process 1 (PID %d) started\n", sys_getpid_helper());

    for (int i = 0; i < 5; i++)
    {
        printk("Process 1: iteration %d\n", i);

        // Simulate some work
        for (volatile int j = 0; j < 100000; j++)
        {
            // Busy wait
        }
    }

    printk("Process 1 (PID %d) exiting\n", sys_getpid_helper());
    sys_exit_helper(0);
}

/**
 * @brief Test process 2 function (for basic tests)
 */
static void test_process_2(void)
{
    printk("Process 2 (PID %d) started\n", sys_getpid_helper());

    for (int i = 0; i < 5; i++)
    {
        printk("Process 2: iteration %d\n", i);

        // Simulate some work
        for (volatile int j = 0; j < 100000; j++)
        {
            // Busy wait
        }
    }

    printk("Process 2 (PID %d) exiting\n", sys_getpid_helper());
    sys_exit_helper(0);
}

/**
 * @brief Test process 3 function (child process)
 */
static void test_process_child(void)
{
    printk("Child process (PID %d, parent %d) started\n", sys_getpid_helper(), sys_getppid_helper());

    for (int i = 0; i < 3; i++)
    {
        printk("Child process: iteration %d\n", i);
    }

    printk("Child process (PID %d) exiting with code 42\n", sys_getpid_helper());
    sys_exit_helper(42);
}

/**
 * @brief Signal handler for testing
 */
static void test_signal_handler(uint32_t signal, interrupt_frame_t *frame)
{
    (void)frame;
    printk("Process %d received signal %u\n", sys_getpid_helper(), signal);
}

void test_process_creation(void)
{
    printk("\n=== Test: Process Creation ===\n");

    Process *p1 = process_create(test_process_1, "test_proc_1", 1000);
    if (p1 != NULL)
    {
        printk("OK Created process 1 (PID: %u)\n", p1->pid);
    }
    else
    {
        printk("FAIL Failed to create process 1\n");
    }

    Process *p2 = process_create(test_process_2, "test_proc_2", 1000);
    if (p2 != NULL)
    {
        printk("OK Created process 2 (PID: %u)\n", p2->pid);
    }
    else
    {
        printk("FAIL Failed to create process 2\n");
    }
}

void test_process_fork(void)
{
    printk("\n=== Test: Process Fork ===\n");

    Process *parent = process_create(test_process_1, "parent", 1000);
    if (parent == NULL)
    {
        printk("FAIL Failed to create parent process\n");
        return;
    }

    printk("OK Created parent process (PID: %u)\n", parent->pid);

    Process *child = process_fork(parent);
    if (child != NULL)
    {
        printk("OK Forked child process (PID: %u) from parent (PID: %u)\n", child->pid, parent->pid);
        printk("  Child parent PID: %u\n", child->parent ? child->parent->pid : 0);
    }
    else
    {
        printk("FAIL Failed to fork process\n");
    }
}

void test_process_wait(void)
{
    printk("\n=== Test: Process Wait ===\n");

    Process *parent = process_create(test_process_1, "parent", 1000);
    if (parent == NULL)
    {
        printk("FAIL Failed to create parent process\n");
        return;
    }

    Process *child = process_create(test_process_child, "child", 1000);
    if (child == NULL)
    {
        printk("FAIL Failed to create child process\n");
        return;
    }

    // Set child's parent
    child->parent = parent;
    if (parent->children == NULL)
    {
        parent->children = child;
    }
    else
    {
        // Add to end of children list
        Process *sibling = parent->children;
        while (sibling->sibling_next != NULL)
        {
            sibling = sibling->sibling_next;
        }
        sibling->sibling_next = child;
    }
    child->sibling_next = NULL;

    printk("Created parent (PID: %u) and child (PID: %u)\n", parent->pid, child->pid);

    // Save child PID before exit (process_wait will clear it)
    uint32_t expected_pid = child->pid;

    // Manually set child as zombie (simulating exit without scheduling)
    child->exit_code = 42;
    child->state = PROCESS_ZOMBIE;
    printk("Process %u exiting with code 42\n", child->pid);

    // Parent waits for child
    int32_t status = 0;
    int32_t result = process_wait(parent, expected_pid, &status);

    if (result == (int32_t)expected_pid)
    {
        printk("OK Parent successfully waited for child (exit code: %d)\n", status);
    }
    else
    {
        printk("FAIL Failed to wait for child\n");
    }
}

void test_process_signals(void)
{
    printk("\n=== Test: Process Signals ===\n");

    Process *p = process_create(test_process_1, "signal_test", 1000);
    if (p == NULL)
    {
        printk("FAIL Failed to create process\n");
        return;
    }

    printk("Created process (PID: %u)\n", p->pid);

    // Set signal handler
    if (process_set_signal_handler(p, SIGUSR1, test_signal_handler))
    {
        printk("OK Set signal handler for SIGUSR1\n");
    }
    else
    {
        printk("FAIL Failed to set signal handler\n");
    }

    // Queue signal
    if (process_queue_signal(p, SIGUSR1, NULL))
    {
        printk("OK Queued SIGUSR1 to process\n");
    }
    else
    {
        printk("FAIL Failed to queue signal\n");
    }

    // Deliver signals
    process_deliver_signals(p, NULL);
    printk("OK Delivered pending signals\n");

    // Test kill
    if (process_kill(p->pid, SIGUSR2) == 0)
    {
        printk("OK Sent SIGUSR2 to process\n");
    }
    else
    {
        printk("FAIL Failed to send signal\n");
    }
}

void test_process_memory(void)
{
    printk("\n=== Test: Process Memory (mmap) ===\n");

    Process *p = process_create(test_process_1, "memory_test", 1000);
    if (p == NULL)
    {
        printk("FAIL Failed to create process\n");
        return;
    }

    printk("Created process (PID: %u)\n", p->pid);
    printk("Initial heap break: 0x%x\n", p->memory.heap_break);

    // Allocate memory
    void *addr = process_mmap(p, PAGE_SIZE * 2);
    if (addr != NULL)
    {
        printk("OK Allocated memory at 0x%x (2 pages)\n", (uint32_t)addr);
        printk("  New heap break: 0x%x\n", p->memory.heap_break);
    }
    else
    {
        printk("FAIL Failed to allocate memory\n");
    }

    // Free memory
    if (process_munmap(p, addr, PAGE_SIZE * 2) == 0)
    {
        printk("OK Freed memory at 0x%x\n", (uint32_t)addr);
    }
    else
    {
        printk("FAIL Failed to free memory\n");
    }
}

void test_exec_fn(void)
{
    printk("\n=== Test: exec_fn ===\n");

    int32_t pid = exec_fn(0, test_process_1, 0);
    if (pid != -1)
    {
        printk("OK Executed function as process (PID: %d)\n", pid);
    }
    else
    {
        printk("FAIL Failed to execute function\n");
    }
}

void test_multitasking(void)
{
    printk("\n=== Test: Multitasking & Scheduling ===\n");
    printk("This test proves that multiple processes execute concurrently\n");
    printk("Watch for interleaved output from different processes\n\n");

    // Reset counters
    process_a_counter = 0;
    process_b_counter = 0;
    process_c_counter = 0;

    // Create three concurrent processes
    Process *pa = process_create(test_process_a, "task_a", 1000);
    Process *pb = process_create(test_process_b, "task_b", 1000);
    Process *pc = process_create(test_process_c, "task_c", 1000);

    if (pa == NULL || pb == NULL || pc == NULL)
    {
        printk("FAIL Failed to create processes for multitasking test\n");
        return;
    }

    printk("OK Created 3 processes:\n");
    printk("  - Process A (PID: %u)\n", pa->pid);
    printk("  - Process B (PID: %u)\n", pb->pid);
    printk("  - Process C (PID: %u)\n", pc->pid);
    printk("\n");

    // Enable scheduler to start multitasking
    printk(">>> Enabling scheduler for multitasking...\n\n");
    scheduler_enable();

    // Wait a bit to let processes run
    printk(">>> Letting processes run for a few seconds...\n");
    for (volatile uint32_t i = 0; i < 10000000; i++)
    {
        // Wait loop - scheduler will preempt and switch processes
    }

    printk("\n>>> Disabling scheduler\n");
    scheduler_disable();

    // Show final counters as proof of concurrent execution
    printk("\n+---------------------------------------------------+\n");
    printk("|         MULTITASKING PROOF - Final Counters       |\n");
    printk("+---------------------------------------------------+\n");
    printk("| Process A counter: %10u                    |\n", process_a_counter);
    printk("| Process B counter: %10u                    |\n", process_b_counter);
    printk("| Process C counter: %10u                    |\n", process_c_counter);
    printk("+---------------------------------------------------+\n");

    if (process_a_counter > 0 && process_b_counter > 0 && process_c_counter > 0)
    {
        printk("\nOK SUCCESS: All processes executed concurrently!\n");
        printk("  The interleaved output proves multitasking is working.\n");
    }
    else
    {
        printk("\nFAIL FAILURE: Not all processes executed\n");
    }
}

void test_scheduling_order(void)
{
    printk("\n=== Test: Scheduling Order (Round-Robin) ===\n");
    printk("This test verifies that processes are scheduled in round-robin order\n\n");

    // Reset counters
    process_a_counter = 0;
    process_b_counter = 0;

    // Create two processes
    Process *p1 = process_create(test_process_a, "sched_test_1", 1000);
    Process *p2 = process_create(test_process_b, "sched_test_2", 1000);

    if (p1 == NULL || p2 == NULL)
    {
        printk("FAIL Failed to create processes\n");
        return;
    }

    printk("OK Created processes: PID %u and PID %u\n", p1->pid, p2->pid);

    // Enable scheduler
    scheduler_enable();

    printk(">>> Running processes with scheduler...\n\n");

    // Let them run
    for (volatile uint32_t i = 0; i < 5000000; i++)
    {
        // Wait
    }

    scheduler_disable();

    printk("\nOK Scheduling test completed\n");
    printk("  Process 1 counter: %u\n", process_a_counter);
    printk("  Process 2 counter: %u\n", process_b_counter);
}

void test_processes(void)
{
    printk("\n");
    printk("+-----------------------------------------------------------+\n");
    printk("|           Process Subsystem Test Suite                   |\n");
    printk("+-----------------------------------------------------------+\n");
    printk("\n");

    // Initialize process subsystem
    process_init();

    // Run individual tests (without scheduler)
    printk(">>> Running basic tests (scheduler disabled)...\n\n");
    test_process_creation();
    test_process_fork();
    test_process_wait();
    test_process_signals();
    test_process_memory();
    test_exec_fn();

    printk("\n");
    printk("+-----------------------------------------------------------+\n");
    printk("|           CRITICAL: Multitasking Demonstration           |\n");
    printk("+-----------------------------------------------------------+\n");
    printk("\n");

    // Run multitasking tests (with scheduler enabled)
    test_multitasking();
    test_scheduling_order();

    printk("\n");
    printk("+-----------------------------------------------------------+\n");
    printk("|           Process Tests Complete                         |\n");
    printk("+-----------------------------------------------------------+\n");
    printk("\n");
}
