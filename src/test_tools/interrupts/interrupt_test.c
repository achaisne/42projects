#include "signal.h"
#include "printk.h"
#include "input/input.h"
#include "output/output.h"
#include "driver/keyboard/PS2.h"
#include "kernel.h"
#include "libc.h"

/**
 * @brief Example signal handler for SIGINT (Ctrl+C simulation)
 * @param signal Signal number
 * @param frame Interrupt frame (may be NULL)
 */
static void example_sigint_handler(uint32_t signal, interrupt_frame_t *frame)
{
    (void)frame;
    printk("\n[SIGNAL TEST] SIGINT (signal %d) received!\n", signal);
    printk("[SIGNAL TEST] This is a custom signal handler\n");
}

/**
 * @brief Example signal handler for SIGUSR1
 * @param signal Signal number
 * @param frame Interrupt frame (may be NULL)
 */
static void example_sigusr1_handler(uint32_t signal, interrupt_frame_t *frame)
{
    (void)frame;
    printk("[SIGNAL TEST] SIGUSR1 (signal %d) received!\n", signal);
}

/**
 * @brief Test signal system functionality
 */
void test_signal_system(void)
{
    printk("\n=== SIGNAL SYSTEM TEST ===\n\n");

    // Test 1: Register handlers
    printk("1. Registering signal handlers...\n");
    if (signal_register(SIGINT, example_sigint_handler))
    {
        printk("   [OK] SIGINT handler registered\n");
    }

    if (signal_register(SIGUSR1, example_sigusr1_handler))
    {
        printk("   [OK] SIGUSR1 handler registered\n");
    }

    // Test 2: Raise signals immediately
    printk("\n2. Raising SIGINT immediately...\n");
    signal_raise(SIGINT, NULL);

    printk("\n3. Raising SIGUSR1 immediately...\n");
    signal_raise(SIGUSR1, NULL);

    // Test 3: Schedule signals for later
    printk("\n4. Scheduling signals for deferred delivery...\n");
    if (signal_schedule(SIGINT, NULL))
    {
        printk("   [OK] SIGINT scheduled\n");
    }

    if (signal_schedule(SIGUSR1, NULL))
    {
        printk("   [OK] SIGUSR1 scheduled\n");
    }

    printk("   Pending signals: %d\n", signal_pending_count());

    // Test 4: Dispatch pending signals
    printk("\n5. Dispatching pending signals...\n");
    signal_dispatch_pending();

    printk("   Pending signals after dispatch: %d\n", signal_pending_count());

    // Test 5: Unregister handlers
    printk("\n6. Unregistering handlers...\n");
    if (signal_unregister(SIGINT))
    {
        printk("   [OK] SIGINT handler unregistered\n");
    }

    // Test 6: Try to raise unhandled signal
    printk("\n7. Raising signal with no handler (should print warning)...\n");
    signal_raise(SIGINT, NULL);

    printk("\n=== SIGNAL SYSTEM TEST COMPLETE ===\n\n");
}

/**
 * @brief Test keyboard layout switching
 */
void test_keyboard_layout(void)
{
    printk("\n=== KEYBOARD LAYOUT TEST ===\n\n");

    // Test current layout
    keyboard_layout_t current = ps2_get_layout();
    const char *layout_name;
    switch (current)
    {
    case LAYOUT_QWERTY:
        layout_name = "QWERTY";
        break;
    case LAYOUT_AZERTY:
        layout_name = "AZERTY (PC)";
        break;
    case LAYOUT_AZERTY_MAC:
        layout_name = "AZERTY (Mac)";
        break;
    default:
        layout_name = "Unknown";
        break;
    }
    printk("1. Current layout: %s\n", layout_name);

    // Switch to AZERTY PC
    printk("\n2. Switching to AZERTY (PC) layout...\n");
    ps2_set_layout(LAYOUT_AZERTY);
    printk("   Current layout: %s\n", (ps2_get_layout() == LAYOUT_AZERTY) ? "AZERTY (PC)" : "Other");

    // Switch to AZERTY Mac
    printk("\n3. Switching to AZERTY (Mac) layout...\n");
    ps2_set_layout(LAYOUT_AZERTY_MAC);
    printk("   Current layout: %s\n", (ps2_get_layout() == LAYOUT_AZERTY_MAC) ? "AZERTY (Mac)" : "Other");

    // Switch back to QWERTY
    printk("\n4. Switching back to QWERTY layout...\n");
    ps2_set_layout(LAYOUT_QWERTY);
    printk("   Current layout: %s\n", (ps2_get_layout() == LAYOUT_QWERTY) ? "QWERTY" : "Other");

    printk("\n=== KEYBOARD LAYOUT TEST COMPLETE ===\n\n");
}

/**
 * @brief Test I/O functions (getchar, putchar, get_line)
 */
void test_io_functions(void)
{
    printk("\n=== I/O FUNCTIONS TEST ===\n\n");

    // Test get_line
    printk("1. Testing get_line() - please enter your name:\n");
    printk("   > ");

    char buffer[128];
    char *result = get_line(buffer, sizeof(buffer));

    if (result != NULL)
    {
        printk("   [OK] Received: '%s'\n", buffer);
        printk("   [OK] Length: %d characters\n", strlen(buffer));
    }
    else
    {
        printk("   [ERROR] get_line() failed\n");
    }

    // Test putchar
    printk("\n2. Testing putchar() - printing alphabet:\n   ");
    for (char c = 'A'; c <= 'Z'; ++c)
    {
        putchar(c);
        if (c == 'M')
        {
            putchar('\n');
            printk("   ");
        }
    }
    putchar('\n');

    // Test input_available
    printk("\n3. Testing input_available()...\n");
    input_flush(); // Clear any pending input
    printk("   Input available: %s\n", input_available() ? "yes" : "no");

    printk("\n=== I/O FUNCTIONS TEST COMPLETE ===\n\n");
}

/**
 * @brief Test stack trace and register save functionality
 */
void test_panic_features(void)
{
    printk("\n=== PANIC FEATURES TEST (non-fatal) ===\n\n");

    // Test save_registers
    saved_registers_t regs;
    printk("1. Testing save_registers()...\n");
    save_registers(&regs);

    printk("   Saved registers:\n");
    printk("   EAX=0x%x EBX=0x%x ECX=0x%x EDX=0x%x\n", regs.eax, regs.ebx, regs.ecx, regs.edx);
    printk("   ESI=0x%x EDI=0x%x EBP=0x%x ESP=0x%x\n", regs.esi, regs.edi, regs.ebp, regs.esp);
    printk("   EIP=0x%x EFLAGS=0x%x\n", regs.eip, regs.eflags);

    // Test save_stack_trace
    stack_frame_t frames[10];
    printk("\n2. Testing save_stack_trace()...\n");
    uint32_t count = save_stack_trace(frames, 10);

    printk("   Captured %d stack frames:\n", count);
    print_stack_trace(frames, count);

    printk("\n=== PANIC FEATURES TEST COMPLETE ===\n\n");
}

/**
 * @brief Run all interrupt/signal/IO tests
 */
void run_all_interrupt_tests(void)
{
    printk("\n");
    printk("╔════════════════════════════════════════════════════════╗\n");
    printk("║  INTERRUPTS & SIGNALS - COMPREHENSIVE TEST SUITE      ║\n");
    printk("╚════════════════════════════════════════════════════════╝\n");

    test_signal_system();
    test_keyboard_layout();
    test_panic_features();

    // I/O test is interactive, so we ask first
    printk("\nDo you want to run interactive I/O tests? (y/n): ");
    char c = getchar();
    putchar(c);
    putchar('\n');

    if (c == 'y' || c == 'Y')
    {
        test_io_functions();
    }

    printk("\n");
    printk("╔════════════════════════════════════════════════════════╗\n");
    printk("║  ALL TESTS COMPLETE                                    ║\n");
    printk("╚════════════════════════════════════════════════════════╝\n");
    printk("\n");
}
