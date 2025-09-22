#include "circular_queue.h"

bool circular_queue_is_empty(circular_queue_t *queue)
{
	return queue->head == queue->tail;
}

static inline unsigned int circular_queue_get_next_index(unsigned int index)
{
	return (index + 1u) % CIRCULAR_QUEUE_SIZE;
}

void circular_queue_enqueue(circular_queue_t *queue, char c)
{
	unsigned int next = circular_queue_get_next_index(queue->head);
	if (next != queue->tail)
	{
		queue->queue[queue->head] = c;
		queue->head = next;
	}
}

char circular_queue_dequeue(circular_queue_t *queue)
{
	char value = queue->queue[queue->tail];
	queue->tail = circular_queue_get_next_index(queue->tail);
	return value;
}
