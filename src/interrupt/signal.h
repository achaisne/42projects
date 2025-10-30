#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "idt.h"

/**
 * @brief Maximum number of signal handlers
 */
#define MAX_SIGNAL_HANDLERS 32

/**
 * @brief Signal numbers (POSIX-like)
 */
#define SIGHUP 1     ///< Hangup
#define SIGINT 2     ///< Interrupt (Ctrl+C)
#define SIGQUIT 3    ///< Quit
#define SIGILL 4     ///< Illegal instruction
#define SIGTRAP 5    ///< Trace/breakpoint trap
#define SIGABRT 6    ///< Abort
#define SIGBUS 7     ///< Bus error
#define SIGFPE 8     ///< Floating point exception
#define SIGKILL 9    ///< Kill (cannot be caught)
#define SIGSEGV 11   ///< Segmentation fault
#define SIGPIPE 13   ///< Broken pipe
#define SIGALRM 14   ///< Alarm clock
#define SIGTERM 15   ///< Termination
#define SIGUSR1 16   ///< User-defined signal 1
#define SIGUSR2 17   ///< User-defined signal 2
#define SIGCHLD 18   ///< Child process status changed
#define SIGCONT 19   ///< Continue if stopped
#define SIGSTOP 20   ///< Stop process (cannot be caught)

/**
 * @brief Signal callback function type
 * @param signal Signal number
 * @param frame Interrupt frame at time of signal (may be NULL)
 */
typedef void (*signal_handler_t)(uint32_t signal, interrupt_frame_t *frame);

/**
 * @brief Scheduled signal structure for deferred signal delivery
 */
typedef struct scheduled_signal_s
{
    uint32_t signal;                 ///< Signal number
    interrupt_frame_t *frame;        ///< Saved frame (may be NULL)
    bool pending;                    ///< true if signal is pending delivery
    struct scheduled_signal_s *next; ///< Next signal in queue
} scheduled_signal_t;

/**
 * @brief Initialize the signal handling system
 */
void init_signal(void);

/**
 * @brief Register a signal handler for a specific signal
 * @param signal Signal number to handle
 * @param handler Function pointer to signal handler
 * @return true on success, false if signal number invalid or already registered
 */
bool signal_register(uint32_t signal, signal_handler_t handler);

/**
 * @brief Unregister a signal handler
 * @param signal Signal number to unregister
 * @return true on success, false if signal not found
 */
bool signal_unregister(uint32_t signal);

/**
 * @brief Send a signal immediately (synchronous delivery)
 * @param signal Signal number
 * @param frame Interrupt frame (may be NULL)
 */
void signal_raise(uint32_t signal, interrupt_frame_t *frame);

/**
 * @brief Schedule a signal for deferred delivery
 * @param signal Signal number
 * @param frame Interrupt frame to save (may be NULL)
 * @return true on success, false if queue is full
 */
bool signal_schedule(uint32_t signal, interrupt_frame_t *frame);

/**
 * @brief Process all pending scheduled signals
 * @note Should be called periodically (e.g., from timer interrupt)
 */
void signal_dispatch_pending(void);

/**
 * @brief Check if a signal has a registered handler
 * @param signal Signal number
 * @return true if handler is registered, false otherwise
 */
bool signal_has_handler(uint32_t signal);

/**
 * @brief Get number of pending signals
 * @return Number of signals waiting to be dispatched
 */
uint32_t signal_pending_count(void);
