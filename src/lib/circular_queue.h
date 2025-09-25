#include <stdint.h>

/**
 * @brief Error codes for circular queue operations
 */
typedef enum CircularQueueStatus
{
    CIRCULAR_QUEUE_OK = 0,
    CIRCULAR_QUEUE_FULL = 1,
    CIRCULAR_QUEUE_EMPTY = 2
} CircularQueueStatus;
#pragma once

#include <stdbool.h>
#define CIRCULAR_QUEUE_SIZE 64 ///< Maximum number of elements in the circular queue

/**
 * @brief Circular queue structure for byte storage.
 * @struct circular_queue_t
 * @var head Index of the next element to enqueue
 * @var tail Index of the next element to dequeue
 * @var queue Byte buffer
 */
typedef struct circular_queue_s
{
    unsigned int head;
    unsigned int tail;
    unsigned char queue[CIRCULAR_QUEUE_SIZE];
} circular_queue_t;

/**
 * @brief Enqueue a byte in the circular queue
 * @param queue Pointer to the circular queue
 * @param value Byte to enqueue
 * @return CIRCULAR_QUEUE_OK if successful, CIRCULAR_QUEUE_FULL if queue is full
 */
CircularQueueStatus circular_queue_enqueue(circular_queue_t *queue, unsigned char value);

/**
 * @brief Dequeue a byte from the circular queue
 * @param queue Pointer to the circular queue
 * @param value Pointer to store dequeued byte
 * @return CIRCULAR_QUEUE_OK if successful, CIRCULAR_QUEUE_EMPTY if queue is empty
 */
CircularQueueStatus circular_queue_dequeue(circular_queue_t *queue, unsigned char *value);

/**
 * @brief Check if the circular queue is empty
 * @param queue Pointer to the circular queue
 * @return true if empty, false otherwise
 */
bool circular_queue_is_empty(const circular_queue_t *queue);

/**
 * @brief Get the number of elements in the circular queue
 * @param queue Pointer to the circular queue
 * @return Number of elements
 */
unsigned int circular_queue_count(const circular_queue_t *queue);

/**
 * @brief Get the number of free slots in the circular queue
 * @param queue Pointer to the circular queue
 * @return Number of free slots
 */
unsigned int circular_queue_free_space(const circular_queue_t *queue);
