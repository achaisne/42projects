#pragma once

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief Test the complete system call infrastructure
 *
 * This function tests all syscalls including:
 * - sys_write: Write to file descriptors
 * - sys_read: Read from file descriptors
 * - Invalid syscall handling
 * - getpid: Get process ID
 * - getuid: Get user ID
 * - getppid: Get parent process ID
 * - signal: Register signal handler
 * - kill: Send signal to process
 * - sbrk: Increase program data space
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
