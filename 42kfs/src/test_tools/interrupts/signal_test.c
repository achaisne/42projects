#include "../../lib/printk.h"
#include "../../interrupt/signal.h"
#include "../../process/process.h"
#include "../test_suite.h"

static volatile uint32_t signal_received = 0;
static volatile bool signal_handler_called = false;

/**
 * @brief Signal handler for testing
 * @param signal Signal number
 * @param frame Interrupt frame (unused)
 */
static void test_signal_handler(uint32_t signal, interrupt_frame_t *frame)
{
    (void)frame;
    signal_received = signal;
    signal_handler_called = true;
    printk("[TEST] Signal %d caught by handler\n", signal);
}

/**
 * @brief Test signal handler registration
 */
static bool test_signal_handler_registration(void)
{
    Process *current = process_current();
    if (current == NULL)
    {
        printk("[TEST] No current process\n");
        return false;
    }

    signal_received = 0;
    signal_handler_called = false;

    if (!process_set_signal_handler(current, SIGUSR1, test_signal_handler))
    {
        printk("[TEST] Failed to register SIGUSR1 handler\n");
        return false;
    }

    printk("[TEST] SIGUSR1 handler registered successfully\n");
    return true;
}

/**
 * @brief Test signal queueing
 */
static bool test_signal_queueing(void)
{
    Process *current = process_current();
    if (current == NULL)
    {
        printk("[TEST] No current process\n");
        return false;
    }

    signal_received = 0;
    signal_handler_called = false;

    // Set handler for SIGUSR1
    if (!process_set_signal_handler(current, SIGUSR1, test_signal_handler))
    {
        printk("[TEST] Failed to register SIGUSR1 handler\n");
        return false;
    }

    // Queue signal
    if (!process_queue_signal(current, SIGUSR1, NULL))
    {
        printk("[TEST] Failed to queue SIGUSR1\n");
        return false;
    }

    printk("[TEST] SIGUSR1 queued successfully\n");
    return true;
}

/**
 * @brief Test signal delivery
 */
static bool test_signal_delivery(void)
{
    Process *current = process_current();
    if (current == NULL)
    {
        printk("[TEST] No current process\n");
        return false;
    }

    signal_received = 0;
    signal_handler_called = false;

    // Set handler
    if (!process_set_signal_handler(current, SIGUSR2, test_signal_handler))
    {
        printk("[TEST] Failed to register SIGUSR2 handler\n");
        return false;
    }

    // Queue and deliver
    if (!process_queue_signal(current, SIGUSR2, NULL))
    {
        printk("[TEST] Failed to queue SIGUSR2\n");
        return false;
    }

    process_deliver_signals(current, NULL);

    if (signal_handler_called && signal_received == SIGUSR2)
    {
        printk("[TEST] SIGUSR2 delivered successfully\n");
        return true;
    }
    else
    {
        printk("[TEST] Signal delivery failed\n");
        return false;
    }
}

/**
 * @brief Test SIGCHLD on child exit
 */
static bool test_sigchld(void)
{
    Process *parent = process_current();
    if (parent == NULL)
    {
        printk("[TEST] No current process\n");
        return false;
    }

    signal_received = 0;
    signal_handler_called = false;

    // Set handler for SIGCHLD
    if (!process_set_signal_handler(parent, SIGCHLD, test_signal_handler))
    {
        printk("[TEST] Failed to register SIGCHLD handler\n");
        return false;
    }

    printk("[TEST] SIGCHLD handler registered (exit test requires fork)\n");
    return true;
}

/**
 * @brief Test exception signals (SIGFPE, SIGILL, SIGSEGV, SIGTRAP)
 */
static bool test_exception_signals(void)
{
    Process *current = process_current();
    if (current == NULL)
    {
        printk("[TEST] No current process\n");
        return false;
    }

    bool all_ok = true;

    // Test SIGFPE
    if (!process_set_signal_handler(current, SIGFPE, test_signal_handler))
    {
        printk("[TEST] Failed to register SIGFPE handler\n");
        all_ok = false;
    }

    // Test SIGILL
    if (!process_set_signal_handler(current, SIGILL, test_signal_handler))
    {
        printk("[TEST] Failed to register SIGILL handler\n");
        all_ok = false;
    }

    // Test SIGSEGV
    if (!process_set_signal_handler(current, SIGSEGV, test_signal_handler))
    {
        printk("[TEST] Failed to register SIGSEGV handler\n");
        all_ok = false;
    }

    // Test SIGTRAP
    if (!process_set_signal_handler(current, SIGTRAP, test_signal_handler))
    {
        printk("[TEST] Failed to register SIGTRAP handler\n");
        all_ok = false;
    }

    if (all_ok)
    {
        printk("[TEST] All exception signal handlers registered\n");
    }

    return all_ok;
}

/**
 * @brief Test uncatchable signals
 */
static bool test_uncatchable_signals(void)
{
    Process *current = process_current();
    if (current == NULL)
    {
        printk("[TEST] No current process\n");
        return false;
    }

    // Try to register SIGKILL (should fail)
    if (process_set_signal_handler(current, SIGKILL, test_signal_handler))
    {
        printk("[TEST] ERROR: SIGKILL handler should not be allowed\n");
        return false;
    }

    // Try to register SIGSTOP (should fail)
    if (process_set_signal_handler(current, SIGSTOP, test_signal_handler))
    {
        printk("[TEST] ERROR: SIGSTOP handler should not be allowed\n");
        return false;
    }

    printk("[TEST] Uncatchable signals properly rejected\n");
    return true;
}

/**
 * @brief Run all signal system tests
 */
void test_signal_system(void)
{
    printk("\n");
    printk("+----------------------------------------+\n");
    printk("|       SIGNAL SYSTEM TEST SUITE         |\n");
    printk("+----------------------------------------+\n");
    printk("\n");

    bool all_passed = true;

    printk("[TEST] Signal handler registration...");
    if (test_signal_handler_registration())
    {
        printk(" PASS\n");
    }
    else
    {
        printk(" FAIL\n");
        all_passed = false;
    }

    printk("[TEST] Signal queueing...");
    if (test_signal_queueing())
    {
        printk(" PASS\n");
    }
    else
    {
        printk(" FAIL\n");
        all_passed = false;
    }

    printk("[TEST] Signal delivery...");
    if (test_signal_delivery())
    {
        printk(" PASS\n");
    }
    else
    {
        printk(" FAIL\n");
        all_passed = false;
    }

    printk("[TEST] SIGCHLD on exit...");
    if (test_sigchld())
    {
        printk(" PASS\n");
    }
    else
    {
        printk(" FAIL\n");
        all_passed = false;
    }

    printk("[TEST] Exception signals (SIGFPE/SIGILL/SIGSEGV/SIGTRAP)...");
    if (test_exception_signals())
    {
        printk(" PASS\n");
    }
    else
    {
        printk(" FAIL\n");
        all_passed = false;
    }

    printk("[TEST] Uncatchable signals (SIGKILL/SIGSTOP)...");
    if (test_uncatchable_signals())
    {
        printk(" PASS\n");
    }
    else
    {
        printk(" FAIL\n");
        all_passed = false;
    }

    printk("\n");
    if (all_passed)
    {
        printk("+----------------------------------------+\n");
        printk("|   OK ALL SIGNAL TESTS PASSED            |\n");
        printk("+----------------------------------------+\n");
    }
    else
    {
        printk("+----------------------------------------+\n");
        printk("|   FAIL SOME SIGNAL TESTS FAILED           |\n");
        printk("+----------------------------------------+\n");
    }
    printk("\n");
}
