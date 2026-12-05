#ifndef QUEUE_H
#define QUEUE_H

#include <stddef.h>
#include <stdbool.h>

typedef struct queue_node queue_node_t;
struct queue_node {
	void* data;
	queue_node_t* next;
};

typedef struct queue {
	queue_node_t* head;
	queue_node_t* tail;
	size_t length;
} queue_t;

queue_t queue_new();
bool queue_enqueue(queue_t* queue, void* data);
void* queue_dequeue(queue_t* queue);
bool queue_is_empty(queue_t* queue);
void queue_empty(queue_t* queue);
void queue_free(queue_t* queue);

#endif
