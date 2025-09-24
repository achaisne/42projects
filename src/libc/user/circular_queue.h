#pragma once

#include <stdbool.h>
#define CIRCULAR_QUEUE_SIZE 64

typedef struct circular_queue_s
{
    unsigned int head;
    unsigned int tail;
    unsigned char queue[CIRCULAR_QUEUE_SIZE];
} circular_queue_t;

bool circular_queue_enqueue(circular_queue_t *queue, unsigned char value);
unsigned char circular_queue_dequeue(circular_queue_t *queue);
bool circular_queue_is_empty(const circular_queue_t *queue);
unsigned int circular_queue_count(const circular_queue_t *queue);
unsigned int circular_queue_free_space(const circular_queue_t *queue);
