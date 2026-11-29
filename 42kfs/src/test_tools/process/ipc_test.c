#include "ipc_test.h"
#include "../../process/process.h"
#include "../../process/ipc.h"
#include "../../lib/printk.h"
#include <stdbool.h>

/**
 * @brief Test IPC channel creation
 */
static bool test_ipc_create_channel(void)
{
    printk("\n=== Test: IPC Channel Creation ===\n");

    Process *p = process_create((void (*)(void))0x1000, "ipc_test", 1000);
    if (p == NULL)
    {
        printk("  [FAIL] FAIL Failed to create process\n");
        return false;
    }

    int32_t channel_id = ipc_create_channel(p);
    if (channel_id < 0)
    {
        printk("  [FAIL] FAIL Failed to create IPC channel\n");
        return false;
    }

    printk("  [PASS] OK Created IPC channel %d for process %u\n", channel_id, p->pid);

    // Clean up
    ipc_close_channel(p, channel_id);
    p->state = PROCESS_UNUSED;

    return true;
}

/**
 * @brief Test IPC connection between two processes
 */
static bool test_ipc_connect(void)
{
    printk("\n=== Test: IPC Connection ===\n");

    Process *p1 = process_create((void (*)(void))0x1000, "sender", 1000);
    Process *p2 = process_create((void (*)(void))0x2000, "receiver", 1000);

    if (p1 == NULL || p2 == NULL)
    {
        printk("  [FAIL] FAIL Failed to create processes\n");
        return false;
    }

    int32_t channel = ipc_create_channel(p1);
    if (channel < 0)
    {
        printk("  [FAIL] FAIL Failed to create channel\n");
        return false;
    }

    int32_t result = ipc_connect(p1, channel, p2->pid);
    if (result < 0)
    {
        printk("  [FAIL] FAIL Failed to connect processes\n");
        return false;
    }

    printk("  [PASS] OK Connected process %u to process %u via channel %d\n", p1->pid, p2->pid, channel);

    // Clean up
    ipc_close_channel(p1, channel);
    p1->state = PROCESS_UNUSED;
    p2->state = PROCESS_UNUSED;

    return true;
}

/**
 * @brief Test IPC send and receive
 */
static bool test_ipc_send_recv(void)
{
    printk("\n=== Test: IPC Send/Receive ===\n");

    Process *sender = process_create((void (*)(void))0x1000, "sender", 1000);
    Process *receiver = process_create((void (*)(void))0x2000, "receiver", 1000);

    if (sender == NULL || receiver == NULL)
    {
        printk("  [FAIL] FAIL Failed to create processes\n");
        return false;
    }

    int32_t channel = ipc_create_channel(sender);
    ipc_connect(sender, channel, receiver->pid);

    // Send message
    const char *message = "Hello via IPC!";
    int32_t sent = ipc_send(sender, channel, message, 15);
    if (sent < 0)
    {
        printk("  [FAIL] FAIL Failed to send message\n");
        return false;
    }

    printk("  [PASS] OK Sent %d bytes from process %u\n", sent, sender->pid);

    // Check pending messages
    if (!ipc_has_messages(sender, channel))
    {
        printk("  [FAIL] FAIL No pending messages detected\n");
        return false;
    }

    uint32_t count = ipc_message_count(sender, channel);
    printk("  [PASS] OK %u message(s) pending\n", count);

    // Receive message
    char buffer[64] = {0};
    int32_t received = ipc_recv(sender, channel, buffer, sizeof(buffer));
    if (received <= 0)
    {
        printk("  [FAIL] FAIL Failed to receive message\n");
        return false;
    }

    printk("  [PASS] OK Received %d bytes: \"%s\"\n", received, buffer);

    // Clean up
    ipc_close_channel(sender, channel);
    sender->state = PROCESS_UNUSED;
    receiver->state = PROCESS_UNUSED;

    return true;
}

/**
 * @brief Test IPC multiple messages
 */
static bool test_ipc_multiple_messages(void)
{
    printk("\n=== Test: IPC Multiple Messages ===\n");

    Process *p = process_create((void (*)(void))0x1000, "multi_ipc", 1000);
    if (p == NULL)
    {
        printk("  [FAIL] FAIL Failed to create process\n");
        return false;
    }

    int32_t channel = ipc_create_channel(p);

    // Send multiple messages
    const char *msg1 = "First";
    const char *msg2 = "Second";
    const char *msg3 = "Third";

    ipc_send(p, channel, msg1, 6);
    ipc_send(p, channel, msg2, 7);
    ipc_send(p, channel, msg3, 6);

    uint32_t count = ipc_message_count(p, channel);
    if (count != 3)
    {
        printk("  [FAIL] FAIL Expected 3 messages, got %u\n", count);
        return false;
    }

    printk("  [PASS] OK Queued 3 messages\n");

    // Receive all messages
    char buffer[64];
    for (uint32_t i = 0; i < 3; i++)
    {
        int32_t received = ipc_recv(p, channel, buffer, sizeof(buffer));
        if (received > 0)
        {
            buffer[received] = '\0';
            printk("  [PASS] OK Message %u: \"%s\"\n", i + 1, buffer);
        }
    }

    // Check queue is empty
    if (ipc_has_messages(p, channel))
    {
        printk("  [FAIL] FAIL Queue should be empty\n");
        return false;
    }

    printk("  [PASS] OK All messages received, queue empty\n");

    // Clean up
    ipc_close_channel(p, channel);
    p->state = PROCESS_UNUSED;

    return true;
}

/**
 * @brief Run all IPC tests
 */
void test_ipc(void)
{
    printk("\n");
    printk("+-----------------------------------------------------------+\n");
    printk("|        IPC (Socket Communication Helpers) Tests          |\n");
    printk("+-----------------------------------------------------------+\n");

    bool all_passed = true;

    all_passed &= test_ipc_create_channel();
    all_passed &= test_ipc_connect();
    all_passed &= test_ipc_send_recv();
    all_passed &= test_ipc_multiple_messages();

    printk("\n");
    if (all_passed)
    {
        printk("+-----------------------------------------------------------+\n");
        printk("|                 OK ALL IPC TESTS PASSED                   |\n");
        printk("+-----------------------------------------------------------+\n");
    }
    else
    {
        printk("+-----------------------------------------------------------+\n");
        printk("|                 FAIL SOME IPC TESTS FAILED                  |\n");
        printk("+-----------------------------------------------------------+\n");
    }
}
