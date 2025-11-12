#include "process_test.h"
#include "../../process/process.h"
#include "../../process/scheduler.h"
#include "../../process/syscall_helpers.h"
#include "../../lib/printk.h"
#include "../../interrupt/interrupts.h"

/**
 * @brief Test process 1 function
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
 * @brief Test process 2 function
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
        printk("✓ Created process 1 (PID: %u)\n", p1->pid);
    }
    else
    {
        printk("✗ Failed to create process 1\n");
    }

    Process *p2 = process_create(test_process_2, "test_proc_2", 1000);
    if (p2 != NULL)
    {
        printk("✓ Created process 2 (PID: %u)\n", p2->pid);
    }
    else
    {
        printk("✗ Failed to create process 2\n");
    }
}

void test_process_fork(void)
{
    printk("\n=== Test: Process Fork ===\n");

    Process *parent = process_create(test_process_1, "parent", 1000);
    if (parent == NULL)
    {
        printk("✗ Failed to create parent process\n");
        return;
    }

    printk("✓ Created parent process (PID: %u)\n", parent->pid);

    Process *child = process_fork(parent);
    if (child != NULL)
    {
        printk("✓ Forked child process (PID: %u) from parent (PID: %u)\n", child->pid, parent->pid);
        printk("  Child parent PID: %u\n", child->parent ? child->parent->pid : 0);
    }
    else
    {
        printk("✗ Failed to fork process\n");
    }
}

void test_process_wait(void)
{
    printk("\n=== Test: Process Wait ===\n");

    Process *parent = process_create(test_process_1, "parent", 1000);
    if (parent == NULL)
    {
        printk("✗ Failed to create parent process\n");
        return;
    }

    Process *child = process_create(test_process_child, "child", 1000);
    if (child == NULL)
    {
        printk("✗ Failed to create child process\n");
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
        printk("✓ Parent successfully waited for child (exit code: %d)\n", status);
    }
    else
    {
        printk("✗ Failed to wait for child\n");
    }
}

void test_process_signals(void)
{
    printk("\n=== Test: Process Signals ===\n");

    Process *p = process_create(test_process_1, "signal_test", 1000);
    if (p == NULL)
    {
        printk("✗ Failed to create process\n");
        return;
    }

    printk("Created process (PID: %u)\n", p->pid);

    // Set signal handler
    if (process_set_signal_handler(p, SIGUSR1, test_signal_handler))
    {
        printk("✓ Set signal handler for SIGUSR1\n");
    }
    else
    {
        printk("✗ Failed to set signal handler\n");
    }

    // Queue signal
    if (process_queue_signal(p, SIGUSR1, NULL))
    {
        printk("✓ Queued SIGUSR1 to process\n");
    }
    else
    {
        printk("✗ Failed to queue signal\n");
    }

    // Deliver signals
    process_deliver_signals(p, NULL);
    printk("✓ Delivered pending signals\n");

    // Test kill
    if (process_kill(p->pid, SIGUSR2) == 0)
    {
        printk("✓ Sent SIGUSR2 to process\n");
    }
    else
    {
        printk("✗ Failed to send signal\n");
    }
}

void test_process_memory(void)
{
    printk("\n=== Test: Process Memory (mmap) ===\n");

    Process *p = process_create(test_process_1, "memory_test", 1000);
    if (p == NULL)
    {
        printk("✗ Failed to create process\n");
        return;
    }

    printk("Created process (PID: %u)\n", p->pid);
    printk("Initial heap break: 0x%x\n", p->memory.heap_break);

    // Allocate memory
    void *addr = process_mmap(p, PAGE_SIZE * 2);
    if (addr != NULL)
    {
        printk("✓ Allocated memory at 0x%x (2 pages)\n", (uint32_t)addr);
        printk("  New heap break: 0x%x\n", p->memory.heap_break);
    }
    else
    {
        printk("✗ Failed to allocate memory\n");
    }

    // Free memory
    if (process_munmap(p, addr, PAGE_SIZE * 2) == 0)
    {
        printk("✓ Freed memory at 0x%x\n", (uint32_t)addr);
    }
    else
    {
        printk("✗ Failed to free memory\n");
    }
}

void test_exec_fn(void)
{
    printk("\n=== Test: exec_fn ===\n");

    int32_t pid = exec_fn(0, test_process_1, 0);
    if (pid != -1)
    {
        printk("✓ Executed function as process (PID: %d)\n", pid);
    }
    else
    {
        printk("✗ Failed to execute function\n");
    }
}

void test_multitasking(void)
{
    printk("\n=== Test: Multitasking ===\n");

    // Initialize scheduler
    scheduler_init();

    // Create multiple processes
    Process *p1 = process_create(test_process_1, "task_1", 1000);
    Process *p2 = process_create(test_process_2, "task_2", 1000);

    if (p1 == NULL || p2 == NULL)
    {
        printk("✗ Failed to create processes for multitasking\n");
        return;
    }

    printk("Created processes: PID %u and PID %u\n", p1->pid, p2->pid);
    printk("✓ Multitasking setup complete\n");
    printk("Note: Enable scheduler with scheduler_enable() to start multitasking\n");
}

void test_processes(void)
{
    printk("\n");
    printk("╔═══════════════════════════════════════════════════════════╗\n");
    printk("║           Process Subsystem Test Suite                   ║\n");
    printk("╚═══════════════════════════════════════════════════════════╝\n");
    printk("\n");

    // Initialize process subsystem
    process_init();

    // Run individual tests
    test_process_creation();
    test_process_fork();
    test_process_wait();
    test_process_signals();
    test_process_memory();
    test_exec_fn();
    test_multitasking();

    printk("\n");
    printk("╔═══════════════════════════════════════════════════════════╗\n");
    printk("║           Process Tests Complete                         ║\n");
    printk("╚═══════════════════════════════════════════════════════════╝\n");
    printk("\n");
}
