#include "syscall_test.h"
#include "printk.h"
#include "syscall.h"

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
 * @brief Test the system call infrastructure
 */
void test_syscalls(void)
{
    printk("\n=== Testing System Call Infrastructure ===\n");

    // Test 1: sys_write with a simple string
    printk("\nTest 1: sys_write to stdout\n");
    const char *test_msg = "Hello from syscall_write!\n";
    int32_t result = syscall_write(1, test_msg, 26);
    printk("sys_write returned: %d (expected 26)\n", result);

    // Test 2: sys_write to stderr
    printk("\nTest 2: sys_write to stderr\n");
    const char *err_msg = "[stderr] This is an error message\n";
    result = syscall_write(2, err_msg, 35);
    printk("sys_write returned: %d (expected 35)\n", result);

    // Test 3: Invalid file descriptor
    printk("\nTest 3: sys_write with invalid fd\n");
    result = syscall_write(42, test_msg, 26);
    printk("sys_write returned: %d (expected -1)\n", result);

    // Test 4: sys_read (not implemented yet)
    printk("\nTest 4: sys_read (stub)\n");
    char buf[64];
    result = syscall_read(0, buf, sizeof(buf));
    printk("sys_read returned: %d (expected -1, not implemented)\n", result);

    // Test 5: Invalid syscall
    printk("\nTest 5: Invalid syscall number\n");
    result = do_syscall(999, 0, 0, 0);
    printk("Invalid syscall returned: %d (expected -1)\n", result);

    printk("\n=== System Call Tests Complete ===\n");
    printk("Note: sys_exit test not performed (would halt the system)\n\n");
}
