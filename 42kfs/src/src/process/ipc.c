#include "ipc.h"
#include "../lib/printk.h"
#include "../lib/libc/libc.h"
#include "../memory/memory.h"

/**
 * @brief Global IPC channels table
 */
static IPCChannel ipc_channels[MAX_IPC_CHANNELS];

/**
 * @brief Next available channel ID
 */
static uint32_t next_channel_id = 1;

/**
 * @brief Initialize IPC subsystem
 */
void ipc_init(void)
{
    memset(ipc_channels, 0, sizeof(ipc_channels));
    next_channel_id = 1;
    printk("IPC subsystem initialized (socket communication helpers)\n");
}

/**
 * @brief Find free IPC channel slot
 * @return Pointer to free channel, or NULL if table is full
 */
static IPCChannel *find_free_channel(void)
{
    for (uint32_t i = 0; i < MAX_IPC_CHANNELS; i++)
    {
        if (ipc_channels[i].state == IPC_CHANNEL_CLOSED && ipc_channels[i].channel_id == 0)
        {
            return &ipc_channels[i];
        }
    }
    return NULL;
}

/**
 * @brief Create an IPC channel for a process
 * @param process Process to create channel for
 * @return Channel ID on success, -1 on failure
 */
int32_t ipc_create_channel(Process *process)
{
    if (process == NULL)
    {
        return -1;
    }

    IPCChannel *channel = find_free_channel();
    if (channel == NULL)
    {
        printk("IPC: No free channels available\n");
        return -1;
    }

    channel->channel_id = next_channel_id++;
    channel->state = IPC_CHANNEL_OPEN;
    channel->owner = process;
    channel->peer = NULL;
    channel->message_queue_head = NULL;
    channel->message_queue_tail = NULL;
    channel->message_count = 0;

    printk("IPC: Created channel %u for process %u\n", channel->channel_id, process->pid);
    return (int32_t)channel->channel_id;
}

/**
 * @brief Close an IPC channel
 * @param process Process that owns the channel
 * @param channel_id Channel ID to close
 * @return 0 on success, -1 on failure
 */
int32_t ipc_close_channel(Process *process, int32_t channel_id)
{
    if (process == NULL || channel_id < 0)
    {
        return -1;
    }

    IPCChannel *channel = ipc_get_channel(process, channel_id);
    if (channel == NULL)
    {
        return -1;
    }

    // Free all pending messages
    IPCMessage *msg = channel->message_queue_head;
    while (msg != NULL)
    {
        IPCMessage *next = msg->next;
        kfree(msg);
        msg = next;
    }

    // Reset channel
    memset(channel, 0, sizeof(IPCChannel));

    printk("IPC: Closed channel %d for process %u\n", channel_id, process->pid);
    return 0;
}

/**
 * @brief Connect two processes via IPC channel (helper for future socket connect)
 * @param source Source process
 * @param source_channel Source channel ID
 * @param target_pid Target process PID
 * @return 0 on success, -1 on failure
 */
int32_t ipc_connect(Process *source, int32_t source_channel, uint32_t target_pid)
{
    if (source == NULL || source_channel < 0)
    {
        return -1;
    }

    IPCChannel *channel = ipc_get_channel(source, source_channel);
    if (channel == NULL)
    {
        return -1;
    }

    // Find target process
    Process *target = process_get_by_pid(target_pid);
    if (target == NULL)
    {
        printk("IPC: Target process %u not found\n", target_pid);
        return -1;
    }

    channel->peer = target;
    printk("IPC: Connected channel %d from process %u to process %u\n", source_channel, source->pid, target_pid);
    return 0;
}

/**
 * @brief Send message through IPC channel (helper for future socket send)
 * @param sender Sender process
 * @param channel_id Channel ID
 * @param data Data to send
 * @param size Size of data
 * @return Number of bytes sent, -1 on failure
 */
int32_t ipc_send(Process *sender, int32_t channel_id, const void *data, uint32_t size)
{
    if (sender == NULL || data == NULL || size == 0 || size > IPC_BUFFER_SIZE)
    {
        return -1;
    }

    IPCChannel *channel = ipc_get_channel(sender, channel_id);
    if (channel == NULL || channel->state != IPC_CHANNEL_OPEN)
    {
        return -1;
    }

    // Allocate message
    IPCMessage *msg = (IPCMessage *)kmalloc(sizeof(IPCMessage));
    if (msg == NULL)
    {
        return -1;
    }

    msg->sender_pid = sender->pid;
    msg->receiver_pid = (channel->peer != NULL) ? channel->peer->pid : 0;
    msg->size = size;
    memcpy(msg->data, data, size);
    msg->next = NULL;

    // Add to queue
    if (channel->message_queue_tail == NULL)
    {
        channel->message_queue_head = msg;
        channel->message_queue_tail = msg;
    }
    else
    {
        channel->message_queue_tail->next = msg;
        channel->message_queue_tail = msg;
    }
    channel->message_count++;

    printk("IPC: Sent %u bytes from process %u via channel %d\n", size, sender->pid, channel_id);
    return (int32_t)size;
}

/**
 * @brief Receive message from IPC channel (helper for future socket recv)
 * @param receiver Receiver process
 * @param channel_id Channel ID
 * @param buffer Buffer to store received data
 * @param size Maximum size to receive
 * @return Number of bytes received, -1 on failure, 0 if no message
 */
int32_t ipc_recv(Process *receiver, int32_t channel_id, void *buffer, uint32_t size)
{
    if (receiver == NULL || buffer == NULL || size == 0)
    {
        return -1;
    }

    IPCChannel *channel = ipc_get_channel(receiver, channel_id);
    if (channel == NULL || channel->state != IPC_CHANNEL_OPEN)
    {
        return -1;
    }

    // Check if there are messages
    if (channel->message_queue_head == NULL)
    {
        return 0; // No messages
    }

    // Dequeue message
    IPCMessage *msg = channel->message_queue_head;
    channel->message_queue_head = msg->next;
    if (channel->message_queue_head == NULL)
    {
        channel->message_queue_tail = NULL;
    }
    channel->message_count--;

    // Copy data to buffer
    uint32_t copy_size = (msg->size < size) ? msg->size : size;
    memcpy(buffer, msg->data, copy_size);

    printk("IPC: Received %u bytes by process %u from channel %d\n", copy_size, receiver->pid, channel_id);

    // Free message
    kfree(msg);

    return (int32_t)copy_size;
}

/**
 * @brief Get IPC channel by ID
 * @param process Process that owns the channel
 * @param channel_id Channel ID
 * @return Pointer to channel, or NULL if not found
 */
IPCChannel *ipc_get_channel(Process *process, int32_t channel_id)
{
    if (process == NULL || channel_id < 0)
    {
        return NULL;
    }

    for (uint32_t i = 0; i < MAX_IPC_CHANNELS; i++)
    {
        if (ipc_channels[i].channel_id == (uint32_t)channel_id && ipc_channels[i].owner == process)
        {
            return &ipc_channels[i];
        }
    }

    return NULL;
}

/**
 * @brief Check if IPC channel has pending messages
 * @param process Process to check
 * @param channel_id Channel ID
 * @return true if messages are pending, false otherwise
 */
bool ipc_has_messages(Process *process, int32_t channel_id)
{
    IPCChannel *channel = ipc_get_channel(process, channel_id);
    if (channel == NULL)
    {
        return false;
    }
    return channel->message_queue_head != NULL;
}

/**
 * @brief Get number of pending messages in IPC channel
 * @param process Process to check
 * @param channel_id Channel ID
 * @return Number of pending messages
 */
uint32_t ipc_message_count(Process *process, int32_t channel_id)
{
    IPCChannel *channel = ipc_get_channel(process, channel_id);
    if (channel == NULL)
    {
        return 0;
    }
    return channel->message_count;
}
