#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "process.h"

/**
 * @brief Maximum number of IPC channels per process
 */
#define MAX_IPC_CHANNELS 32

/**
 * @brief IPC message buffer size
 */
#define IPC_BUFFER_SIZE 256

/**
 * @brief IPC channel states
 */
typedef enum IPCChannelState
{
    IPC_CHANNEL_CLOSED = 0,  ///< Channel is not in use
    IPC_CHANNEL_OPEN = 1,    ///< Channel is open and ready
    IPC_CHANNEL_BLOCKED = 2  ///< Channel is blocked (waiting)
} IPCChannelState;

/**
 * @brief IPC message structure
 */
typedef struct IPCMessage
{
    uint32_t sender_pid;              ///< PID of sender process
    uint32_t receiver_pid;            ///< PID of receiver process
    uint32_t size;                    ///< Size of message data
    uint8_t data[IPC_BUFFER_SIZE];    ///< Message data
    struct IPCMessage *next;          ///< Next message in queue
} IPCMessage;

/**
 * @brief IPC channel structure (helper for future socket implementation)
 */
typedef struct IPCChannel
{
    uint32_t channel_id;              ///< Unique channel identifier
    IPCChannelState state;            ///< Channel state
    Process *owner;                   ///< Process that owns this channel
    Process *peer;                    ///< Connected peer process (if any)
    IPCMessage *message_queue_head;   ///< Head of message queue
    IPCMessage *message_queue_tail;   ///< Tail of message queue
    uint32_t message_count;           ///< Number of messages in queue
} IPCChannel;

/**
 * @brief Initialize IPC subsystem
 */
void ipc_init(void);

/**
 * @brief Create an IPC channel for a process
 * @param process Process to create channel for
 * @return Channel ID on success, -1 on failure
 */
int32_t ipc_create_channel(Process *process);

/**
 * @brief Close an IPC channel
 * @param process Process that owns the channel
 * @param channel_id Channel ID to close
 * @return 0 on success, -1 on failure
 */
int32_t ipc_close_channel(Process *process, int32_t channel_id);

/**
 * @brief Connect two processes via IPC channel (helper for future socket connect)
 * @param source Source process
 * @param source_channel Source channel ID
 * @param target_pid Target process PID
 * @return 0 on success, -1 on failure
 */
int32_t ipc_connect(Process *source, int32_t source_channel, uint32_t target_pid);

/**
 * @brief Send message through IPC channel (helper for future socket send)
 * @param sender Sender process
 * @param channel_id Channel ID
 * @param data Data to send
 * @param size Size of data
 * @return Number of bytes sent, -1 on failure
 */
int32_t ipc_send(Process *sender, int32_t channel_id, const void *data, uint32_t size);

/**
 * @brief Receive message from IPC channel (helper for future socket recv)
 * @param receiver Receiver process
 * @param channel_id Channel ID
 * @param buffer Buffer to store received data
 * @param size Maximum size to receive
 * @return Number of bytes received, -1 on failure, 0 if no message
 */
int32_t ipc_recv(Process *receiver, int32_t channel_id, void *buffer, uint32_t size);

/**
 * @brief Get IPC channel by ID
 * @param process Process that owns the channel
 * @param channel_id Channel ID
 * @return Pointer to channel, or NULL if not found
 */
IPCChannel *ipc_get_channel(Process *process, int32_t channel_id);

/**
 * @brief Check if IPC channel has pending messages
 * @param process Process to check
 * @param channel_id Channel ID
 * @return true if messages are pending, false otherwise
 */
bool ipc_has_messages(Process *process, int32_t channel_id);

/**
 * @brief Get number of pending messages in IPC channel
 * @param process Process to check
 * @param channel_id Channel ID
 * @return Number of pending messages
 */
uint32_t ipc_message_count(Process *process, int32_t channel_id);
