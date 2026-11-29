#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "idt.h"

/**
 * @brief Maximum number of system calls supported
 */
#define MAX_SYSCALLS 256

/**
 * @brief System call numbers (following Linux i386 convention)
 */
#define SYS_EXIT 1     ///< Terminate process
#define SYS_FORK 2     ///< Fork process
#define SYS_READ 3     ///< Read from file descriptor
#define SYS_WRITE 4    ///< Write to file descriptor
#define SYS_OPEN 5     ///< Open file
#define SYS_CLOSE 6    ///< Close file descriptor
#define SYS_WAIT 7     ///< Wait for child process (waitpid)
#define SYS_GETPID 20  ///< Get process ID
#define SYS_GETUID 24  ///< Get user ID
#define SYS_KILL 37    ///< Send signal to process
#define SYS_SIGNAL 48  ///< Set signal handler
#define SYS_BRK 45     ///< Change data segment size
#define SYS_GETPPID 64 ///< Get parent process ID
#define SYS_SBRK 213   ///< Increase program data space (non-standard)
#define SYS_MMAP 90    ///< Map memory
#define SYS_MUNMAP 91  ///< Unmap memory

/**
 * @brief System call handler function pointer type
 * @param frame Interrupt frame containing registers with syscall arguments
 * @return Return value of the system call (placed in EAX)
 */
typedef int32_t (*syscall_fn_t)(interrupt_frame_t *frame);

/**
 * @brief Initialize the system call interface
 *
 * This function sets up the syscall handler in the IDT (interrupt 0x80)
 * and initializes the system call table with base implementations.
 */
void init_syscall(void);

/**
 * @brief Main system call handler (called from interrupt 0x80)
 * @param frame Interrupt frame containing syscall number in EAX and arguments
 *
 * Arguments convention (Linux i386):
 * - EAX: syscall number
 * - EBX: arg1
 * - ECX: arg2
 * - EDX: arg3
 * - ESI: arg4
 * - EDI: arg5
 * Return value is placed in EAX
 */
void syscall_handler(interrupt_frame_t *frame);

/**
 * @brief Register a custom syscall handler
 * @param syscall_num System call number
 * @param handler Function pointer to syscall implementation
 * @return true on success, false if syscall_num is invalid
 */
bool syscall_register(uint32_t syscall_num, syscall_fn_t handler);
