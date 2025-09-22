#pragma once

#include <stdbool.h>
#define CIRCULAR_QUEUE_SIZE 64

typedef struct circular_queue_s
{
	unsigned int head;
	unsigned int tail;
	char queue[CIRCULAR_QUEUE_SIZE];
} circular_queue_t;

void circular_queue_enqueue(circular_queue_t *queue, char c);
char circular_queue_dequeue(circular_queue_t *queue);
bool circular_queue_is_empty(circular_queue_t *queue);
