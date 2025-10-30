#pragma once

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief Test the system call infrastructure
 * 
 * This function tests the syscall mechanism by calling various syscalls
 * directly through the INT 0x80 interface.
 */
void test_syscalls(void);

/**
 * @brief Wrapper for sys_write syscall
 * @param fd File descriptor (1=stdout, 2=stderr)
 * @param buf Buffer containing data to write
 * @param count Number of bytes to write
 * @return Number of bytes written, or -1 on error
 */
int32_t syscall_write(int32_t fd, const char *buf, uint32_t count);

/**
 * @brief Wrapper for sys_read syscall
 * @param fd File descriptor
 * @param buf Buffer to read data into
 * @param count Maximum number of bytes to read
 * @return Number of bytes read, or -1 on error
 */
int32_t syscall_read(int32_t fd, void *buf, uint32_t count);

/**
 * @brief Wrapper for sys_exit syscall
 * @param status Exit status code
 * @note This function does not return
 */
void syscall_exit(int32_t status) __attribute__((noreturn));
