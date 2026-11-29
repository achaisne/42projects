#include "signal.h"
#include "printk.h"
#include "memory/memory.h"
#include <stddef.h>

// Macros locales
#define MAX_PENDING_SIGNALS 64 ///< Maximum pending signals in queue

// Variables globales statiques
static signal_handler_t signal_handlers[MAX_SIGNAL_HANDLERS] = {NULL};
static scheduled_signal_t *pending_signals_head = NULL;
static scheduled_signal_t *pending_signals_tail = NULL;
static uint32_t pending_signal_count = 0;

// Prototypes statiques
/**
 * @brief Allocate a new scheduled signal structure
 * @return Pointer to allocated structure, or NULL on failure
 */
static scheduled_signal_t *alloc_scheduled_signal(void);

/**
 * @brief Free a scheduled signal structure
 * @param sig Pointer to structure to free
 */
static void free_scheduled_signal(scheduled_signal_t *sig);

/**
 * @brief Initialize the signal handling system
 */
void init_signal(void)
{
    // Clear all handlers
    for (uint32_t i = 0; i < MAX_SIGNAL_HANDLERS; ++i)
    {
        signal_handlers[i] = NULL;
    }

    pending_signals_head = NULL;
    pending_signals_tail = NULL;
    pending_signal_count = 0;

    printk("[SIGNAL] Signal handling system initialized\n");
}

/**
 * @brief Register a signal handler for a specific signal
 * @param signal Signal number to handle
 * @param handler Function pointer to signal handler
 * @return true on success, false if signal number invalid or already registered
 */
bool signal_register(uint32_t signal, signal_handler_t handler)
{
    if (signal == 0 || signal >= MAX_SIGNAL_HANDLERS)
    {
        return false;
    }

    if (handler == NULL)
    {
        return false;
    }

    // SIGKILL and SIGSTOP cannot be caught
    if (signal == SIGKILL || signal == SIGSTOP)
    {
        printk("[SIGNAL] Cannot register handler for signal %d (uncatchable)\n", signal);
        return false;
    }

    if (signal_handlers[signal] != NULL)
    {
        printk("[SIGNAL] Warning: replacing existing handler for signal %d\n", signal);
    }

    signal_handlers[signal] = handler;
    return true;
}

/**
 * @brief Unregister a signal handler
 * @param signal Signal number to unregister
 * @return true on success, false if signal not found
 */
bool signal_unregister(uint32_t signal)
{
    if (signal == 0 || signal >= MAX_SIGNAL_HANDLERS)
    {
        return false;
    }

    if (signal_handlers[signal] == NULL)
    {
        return false;
    }

    signal_handlers[signal] = NULL;
    return true;
}

/**
 * @brief Send a signal immediately (synchronous delivery)
 * @param signal Signal number
 * @param frame Interrupt frame (may be NULL)
 */
void signal_raise(uint32_t signal, interrupt_frame_t *frame)
{
    if (signal == 0 || signal >= MAX_SIGNAL_HANDLERS)
    {
        printk("[SIGNAL] Invalid signal number: %d\n", signal);
        return;
    }

    signal_handler_t handler = signal_handlers[signal];

    if (handler == NULL)
    {
        printk("[SIGNAL] No handler registered for signal %d\n", signal);
        return;
    }

    // Call handler immediately
    handler(signal, frame);
}

/**
 * @brief Allocate a new scheduled signal structure
 * @return Pointer to allocated structure, or NULL on failure
 */
static scheduled_signal_t *alloc_scheduled_signal(void)
{
    scheduled_signal_t *sig = (scheduled_signal_t *)kmalloc(sizeof(scheduled_signal_t));

    if (sig == NULL)
    {
        return NULL;
    }

    sig->signal = 0;
    sig->frame = NULL;
    sig->pending = false;
    sig->next = NULL;

    return sig;
}

/**
 * @brief Free a scheduled signal structure
 * @param sig Pointer to structure to free
 */
static void free_scheduled_signal(scheduled_signal_t *sig)
{
    if (sig == NULL)
    {
        return;
    }

    // Free saved frame if allocated
    if (sig->frame != NULL)
    {
        kfree(sig->frame);
    }

    kfree(sig);
}

/**
 * @brief Schedule a signal for deferred delivery
 * @param signal Signal number
 * @param frame Interrupt frame to save (may be NULL)
 * @return true on success, false if queue is full
 */
bool signal_schedule(uint32_t signal, interrupt_frame_t *frame)
{
    if (signal == 0 || signal >= MAX_SIGNAL_HANDLERS)
    {
        return false;
    }

    if (pending_signal_count >= MAX_PENDING_SIGNALS)
    {
        printk("[SIGNAL] Warning: pending signal queue full, dropping signal %d\n", signal);
        return false;
    }

    scheduled_signal_t *sig = alloc_scheduled_signal();

    if (sig == NULL)
    {
        printk("[SIGNAL] Failed to allocate scheduled signal\n");
        return false;
    }

    sig->signal = signal;
    sig->pending = true;

    // Copy frame if provided
    if (frame != NULL)
    {
        sig->frame = (interrupt_frame_t *)kmalloc(sizeof(interrupt_frame_t));
        if (sig->frame != NULL)
        {
            *sig->frame = *frame;
        }
    }
    else
    {
        sig->frame = NULL;
    }

    // Add to tail of queue
    if (pending_signals_tail == NULL)
    {
        pending_signals_head = sig;
        pending_signals_tail = sig;
    }
    else
    {
        pending_signals_tail->next = sig;
        pending_signals_tail = sig;
    }

    pending_signal_count++;

    return true;
}

/**
 * @brief Process all pending scheduled signals
 * @note Should be called periodically (e.g., from timer interrupt)
 */
void signal_dispatch_pending(void)
{
    scheduled_signal_t *current = pending_signals_head;

    while (current != NULL)
    {
        scheduled_signal_t *next = current->next;

        if (current->pending)
        {
            // Deliver signal
            signal_raise(current->signal, current->frame);
            current->pending = false;
        }

        // Remove from queue and free
        free_scheduled_signal(current);

        current = next;
    }

    // Reset queue
    pending_signals_head = NULL;
    pending_signals_tail = NULL;
    pending_signal_count = 0;
}

/**
 * @brief Check if a signal has a registered handler
 * @param signal Signal number
 * @return true if handler is registered, false otherwise
 */
bool signal_has_handler(uint32_t signal)
{
    if (signal == 0 || signal >= MAX_SIGNAL_HANDLERS)
    {
        return false;
    }

    return (signal_handlers[signal] != NULL);
}

/**
 * @brief Get number of pending signals
 * @return Number of signals waiting to be dispatched
 */
uint32_t signal_pending_count(void)
{
    return pending_signal_count;
}
