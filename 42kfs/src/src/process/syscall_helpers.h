#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "../interrupt/signal.h"

/**
 * @brief Fork syscall helper
 * @return Child PID in parent, 0 in child, -1 on error
 */
int32_t sys_fork_helper(void);

/**
 * @brief Wait syscall helper
 * @param pid Process ID to wait for (-1 for any child)
 * @param status Pointer to store exit status
 * @return PID of exited child, -1 on error
 */
int32_t sys_wait_helper(int32_t pid, int32_t *status);

/**
 * @brief Exit syscall helper
 * @param status Exit status code
 */
void sys_exit_helper(int32_t status);

/**
 * @brief Get user ID syscall helper
 * @return User ID
 */
uint32_t sys_getuid_helper(void);

/**
 * @brief Signal syscall helper
 * @param signum Signal number
 * @param handler Signal handler function
 * @return 0 on success, -1 on error
 */
int32_t sys_signal_helper(uint32_t signum, signal_handler_t handler);

/**
 * @brief Kill syscall helper
 * @param pid Process ID to send signal to
 * @param sig Signal number
 * @return 0 on success, -1 on error
 */
int32_t sys_kill_helper(int32_t pid, uint32_t sig);

/**
 * @brief Get process ID syscall helper
 * @return Process ID
 */
int32_t sys_getpid_helper(void);

/**
 * @brief Get parent process ID syscall helper
 * @return Parent process ID
 */
int32_t sys_getppid_helper(void);

/**
 * @brief Change program break (sbrk syscall helper)
 * @param increment Number of bytes to increment/decrement
 * @return Previous break value, or (void *)-1 on error
 */
void *sys_sbrk_helper(int32_t increment);

/**
 * @brief Map memory (mmap syscall helper)
 * @param addr Desired address (ignored for now)
 * @param length Size to map
 * @param prot Protection flags (ignored for now)
 * @param flags Mapping flags (ignored for now)
 * @return Mapped address, or (void *)-1 on error
 */
void *sys_mmap_helper(void *addr, uint32_t length, int32_t prot, int32_t flags);

/**
 * @brief Unmap memory (munmap syscall helper)
 * @param addr Address to unmap
 * @param length Size to unmap
 * @return 0 on success, -1 on error
 */
int32_t sys_munmap_helper(void *addr, uint32_t length);
