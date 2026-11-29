/*
 * Example: How to integrate syscall tests in kernel_main()
 *
 * Add this code to src/kernel.c to test the syscall infrastructure:
 */

#if 0 // Set to 1 to enable syscall tests

#include "syscall_test.h"

void kernel_main()
{
    // ... existing initialization code ...
    memory_init();
    init_interrupt();
    
    // Test system calls
    printk("\n=== Starting Syscall Tests ===\n");
    test_syscalls();
    
    // Optional: test individual syscall wrappers
    printk("\n=== Testing Syscall Wrappers ===\n");
    
    // Test sys_write
    const char *msg = "Direct syscall_write test!\n";
    int32_t result = syscall_write(1, msg, 27);
    printk("syscall_write returned: %d\n", result);
    
    // Continue with normal kernel initialization
    timer_init(10);
    keyboard_init();
    tty_init();
    // ...
}

#endif
