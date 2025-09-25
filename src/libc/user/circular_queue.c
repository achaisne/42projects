#include "circular_queue.h"

bool circular_queue_is_empty(const circular_queue_t *queue)
{
    return queue->head == queue->tail;
}

static inline unsigned int circular_queue_get_next_index(unsigned int index)
{
    return (index + 1u) % CIRCULAR_QUEUE_SIZE;
}

CircularQueueStatus circular_queue_enqueue(circular_queue_t *queue, unsigned char value)
{
    unsigned int next = circular_queue_get_next_index(queue->head);
    if (next == queue->tail)
    {
        return CIRCULAR_QUEUE_FULL;
    }
    queue->queue[queue->head] = value;
    queue->head = next;
    return CIRCULAR_QUEUE_OK;
}

CircularQueueStatus circular_queue_dequeue(circular_queue_t *queue, unsigned char *value)
{
    if (queue->head == queue->tail)
    {
        return CIRCULAR_QUEUE_EMPTY;
    }
    *value = queue->queue[queue->tail];
    queue->tail = circular_queue_get_next_index(queue->tail);
    return CIRCULAR_QUEUE_OK;
}

unsigned int circular_queue_count(const circular_queue_t *queue)
{
    if (queue->head >= queue->tail)
    {
        return queue->head - queue->tail;
    }
    return CIRCULAR_QUEUE_SIZE - (queue->tail - queue->head);
}

unsigned int circular_queue_free_space(const circular_queue_t *queue)
{
    return (CIRCULAR_QUEUE_SIZE - 1) - circular_queue_count(queue);
}
