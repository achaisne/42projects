#include "syscall_test.h"
#include "printk.h"
#include "syscall.h"
#include "signal.h"
#include "process/process.h"
#include <stdbool.h>

/**
 * @brief Test signal handler for syscall tests
 */
static volatile uint32_t signal_received = 0;
static volatile uint32_t signal_count = 0;

/**
 * @brief Signal handler for testing
 * @param signal Signal number
 * @param frame Interrupt frame (unused)
 */
static void test_signal_handler(uint32_t signal, interrupt_frame_t *frame)
{
    (void)frame;
    signal_received = signal;
    signal_count++;
    printk("  [INFO] Signal %d received (count=%d)\n", signal, signal_count);
}

/**
 * @brief Execute a syscall using INT 0x80
 * @param syscall_num System call number
 * @param arg1 First argument (EBX)
 * @param arg2 Second argument (ECX)
 * @param arg3 Third argument (EDX)
 * @return Syscall return value (from EAX)
 */
static inline int32_t do_syscall(uint32_t syscall_num, uint32_t arg1, uint32_t arg2, uint32_t arg3)
{
    int32_t result;

    __asm__ volatile("int $0x80" : "=a"(result) : "a"(syscall_num), "b"(arg1), "c"(arg2), "d"(arg3) : "memory");

    return result;
}

/**
 * @brief Wrapper for sys_write syscall
 */
int32_t syscall_write(int32_t fd, const char *buf, uint32_t count)
{
    return do_syscall(SYS_WRITE, (uint32_t)fd, (uint32_t)buf, count);
}

/**
 * @brief Wrapper for sys_read syscall
 */
int32_t syscall_read(int32_t fd, void *buf, uint32_t count)
{
    return do_syscall(SYS_READ, (uint32_t)fd, (uint32_t)buf, count);
}

/**
 * @brief Wrapper for sys_exit syscall
 */
void syscall_exit(int32_t status)
{
    do_syscall(SYS_EXIT, (uint32_t)status, 0, 0);

    // Should never reach here
    while (1)
    {
        __asm__ volatile("hlt");
    }
}

/**
 * @brief Test sys_write syscall
 */
static bool test_sys_write(void)
{
    printk("\n=== Test 1: sys_write ===\n");

    // Test 1a: write to stdout
    const char *test_msg = "Hello from syscall_write!\n";
    int32_t result = syscall_write(1, test_msg, 26);
    printk("  Write to stdout: returned %d (expected 26) ", result);
    if (result == 26)
    {
        printk("[OK] OK\n");
    }
    else
    {
        printk("[FAIL] FAIL\n");
        return false;
    }

    // Test 1b: write to stderr
    const char *err_msg = "[stderr] This is an error message\n";
    result = syscall_write(2, err_msg, 35);
    printk("  Write to stderr: returned %d (expected 35) ", result);
    if (result == 35)
    {
        printk("[OK] OK\n");
    }
    else
    {
        printk("[FAIL] FAIL\n");
        return false;
    }

    // Test 1c: invalid file descriptor
    result = syscall_write(42, test_msg, 26);
    printk("  Invalid fd: returned %d (expected -1) ", result);
    if (result == -1)
    {
        printk("[OK] OK\n");
    }
    else
    {
        printk("[FAIL] FAIL\n");
        return false;
    }

    return true;
}

/**
 * @brief Test sys_read syscall
 */
static bool test_sys_read(void)
{
    printk("\n=== Test 2: sys_read ===\n");

    char buf[64];
    int32_t result = syscall_read(0, buf, sizeof(buf));
    printk("  Read from stdin: returned %d (expected -1, not implemented) ", result);
    if (result == -1)
    {
        printk("[OK] OK\n");
        return true;
    }
    else
    {
        printk("[FAIL] FAIL\n");
        return false;
    }
}

/**
 * @brief Test invalid syscall number
 */
static bool test_invalid_syscall(void)
{
    printk("\n=== Test 3: Invalid Syscall ===\n");

    int32_t result = do_syscall(999, 0, 0, 0);
    printk("  Invalid syscall 999: returned %d (expected -1) ", result);
    if (result == -1)
    {
        printk("[OK] OK\n");
        return true;
    }
    else
    {
        printk("[FAIL] FAIL\n");
        return false;
    }
}

/**
 * @brief Test getpid syscall
 */
static bool test_getpid_syscall(void)
{
    printk("\n=== Test 4: getpid ===\n");

    uint32_t pid;
    __asm__ volatile("mov $20, %%eax\n"
                     "int $0x80\n"
                     "mov %%eax, %0"
                     : "=r"(pid)
                     :
                     : "eax");

    printk("  getpid returned: %d ", pid);

    Process *current = process_current();
    if (current == NULL)
    {
        printk("[FAIL] FAIL No current process\n");
        return false;
    }

    if (pid == current->pid)
    {
        printk("[OK] OK\n");
        return true;
    }
    else
    {
        printk("[FAIL] FAIL Expected %d\n", current->pid);
        return false;
    }
}

/**
 * @brief Test getuid syscall
 */
static bool test_getuid_syscall(void)
{
    printk("\n=== Test 5: getuid ===\n");

    uint32_t uid;
    __asm__ volatile("mov $24, %%eax\n"
                     "int $0x80\n"
                     "mov %%eax, %0"
                     : "=r"(uid)
                     :
                     : "eax");

    printk("  getuid returned: %d ", uid);

    Process *current = process_current();
    if (current == NULL)
    {
        printk("[FAIL] FAIL No current process\n");
        return false;
    }

    if (uid == current->uid)
    {
        printk("[OK] OK\n");
        return true;
    }
    else
    {
        printk("[FAIL] FAIL Expected %d\n", current->uid);
        return false;
    }
}

/**
 * @brief Test getppid syscall
 */
static bool test_getppid_syscall(void)
{
    printk("\n=== Test 6: getppid ===\n");

    int32_t ppid;
    __asm__ volatile("mov $64, %%eax\n"
                     "int $0x80\n"
                     "mov %%eax, %0"
                     : "=r"(ppid)
                     :
                     : "eax");

    printk("  getppid returned: %d ", ppid);

    Process *current = process_current();
    if (current == NULL)
    {
        printk("[FAIL] FAIL No current process\n");
        return false;
    }

    if (current->parent == NULL)
    {
        if (ppid == -1)
        {
            printk("[OK] OK (no parent)\n");
            return true;
        }
        else
        {
            printk("[FAIL] FAIL Expected -1 for no parent\n");
            return false;
        }
    }

    if (ppid == (int32_t)current->parent->pid)
    {
        printk("[OK] OK\n");
        return true;
    }
    else
    {
        printk("[FAIL] FAIL Expected %d\n", current->parent->pid);
        return false;
    }
}

/**
 * @brief Test signal syscall registration
 */
static bool test_signal_syscall(void)
{
    printk("\n=== Test 7: signal ===\n");

    signal_received = 0;
    signal_count = 0;

    int32_t result;
    __asm__ volatile("mov $48, %%eax\n"
                     "mov %1, %%ebx\n"
                     "mov %2, %%ecx\n"
                     "int $0x80\n"
                     "mov %%eax, %0"
                     : "=r"(result)
                     : "r"(SIGUSR1), "r"(test_signal_handler)
                     : "eax", "ebx", "ecx");

    printk("  signal(SIGUSR1, handler): returned %d ", result);
    if (result == 0)
    {
        printk("[OK] OK\n");
        return true;
    }
    else
    {
        printk("[FAIL] FAIL\n");
        return false;
    }
}

/**
 * @brief Test kill syscall
 */
static bool test_kill_syscall(void)
{
    printk("\n=== Test 8: kill ===\n");

    Process *current = process_current();
    if (current == NULL)
    {
        printk("  [FAIL] FAIL No current process\n");
        return false;
    }

    signal_received = 0;
    signal_count = 0;

    // Register handler first
    if (!test_signal_syscall())
    {
        return false;
    }

    // Send signal to self
    int32_t result;
    __asm__ volatile("mov $37, %%eax\n"
                     "mov %1, %%ebx\n"
                     "mov %2, %%ecx\n"
                     "int $0x80\n"
                     "mov %%eax, %0"
                     : "=r"(result)
                     : "r"(current->pid), "r"(SIGUSR1)
                     : "eax", "ebx", "ecx");

    printk("  kill(self, SIGUSR1): returned %d ", result);
    if (result != 0)
    {
        printk("[FAIL] FAIL\n");
        return false;
    }

    // Deliver pending signals
    printk("[INFO] Delivering pending signals...\n");
    process_deliver_signals(current, NULL);

    if (signal_received == SIGUSR1)
    {
        printk("  Signal delivered successfully [OK] OK\n");
        return true;
    }
    else
    {
        printk("  [FAIL] FAIL Signal not received\n");
        return false;
    }
}

/**
 * @brief Test sbrk syscall
 */
static bool test_sbrk_syscall(void)
{
    printk("\n=== Test 9: sbrk ===\n");

    void *old_brk;
    void *new_brk;

    // Get current break
    __asm__ volatile("mov $213, %%eax\n"
                     "mov $0, %%ebx\n"
                     "int $0x80\n"
                     "mov %%eax, %0"
                     : "=r"(old_brk)
                     :
                     : "eax", "ebx");

    printk("  Current break: %p\n", old_brk);

    // Increase break by 4096 bytes
    __asm__ volatile("mov $213, %%eax\n"
                     "mov $4096, %%ebx\n"
                     "int $0x80\n"
                     "mov %%eax, %0"
                     : "=r"(new_brk)
                     :
                     : "eax", "ebx");

    printk("  New break after sbrk(4096): %p ", new_brk);

    if (old_brk == new_brk)
    {
        printk("[OK] OK\n");

        Process *current = process_current();
        if (current != NULL)
        {
            printk("  [INFO] Heap break increased successfully\n");
        }
        return true;
    }
    else
    {
        printk("[FAIL] FAIL Break mismatch\n");
        return false;
    }
}

/**
 * @brief Test the complete system call infrastructure
 */
void test_syscalls(void)
{
    printk("\n");
    printk("+----------------------------------------+\n");
    printk("|   System Call Test Suite               |\n");
    printk("+----------------------------------------+\n");

    uint32_t passed = 0;
    uint32_t total = 9;

    if (test_sys_write())
    {
        passed++;
    }
    if (test_sys_read())
    {
        passed++;
    }
    if (test_invalid_syscall())
    {
        passed++;
    }
    if (test_getpid_syscall())
    {
        passed++;
    }
    if (test_getuid_syscall())
    {
        passed++;
    }
    if (test_getppid_syscall())
    {
        passed++;
    }
    if (test_signal_syscall())
    {
        passed++;
    }
    if (test_kill_syscall())
    {
        passed++;
    }
    if (test_sbrk_syscall())
    {
        passed++;
    }

    printk("\n");
    printk("+----------------------------------------+\n");
    if (passed == total)
    {
        printk("|   ALL SYSCALL TESTS PASSED OK           |\n");
    }
    else
    {
        printk("|   SOME SYSCALL TESTS FAILED FAIL          |\n");
    }
    printk("+----------------------------------------+\n");
    printk("\n");
    printk("Results: %d/%d tests passed\n", passed, total);
    printk("[INFO] Note: sys_exit test not performed (would halt the system)\n");
    printk("\n");
}
