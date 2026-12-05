#include "queue.h"

#include <stdlib.h>
#include <stddef.h>
#include <stdbool.h>

queue_t queue_new() {
	return (queue_t){
		.head = NULL,
		.length = 0
	};
}

queue_node_t* queue_node_new() {
	queue_node_t* node = (queue_node_t*)malloc(sizeof(queue_node_t));
	if (node == NULL)
		return NULL;

	node->data = NULL;
	node->next = NULL;

	return node;
}

void queue_node_free(queue_node_t* node) {
	free(node);
}

bool queue_enqueue(queue_t* queue, void* data) {
	if (queue == NULL)
		return false;

	queue_node_t* node = queue_node_new();
	if (node == NULL)
		return false;

	node->data = data;

	if (queue->head == NULL) {
		queue->head = node;
		queue->tail = node;
		queue->length++;
		return true;
	}

	queue->tail->next = node;
	queue->tail = node;
	queue->length++;

	return true;
}

void* queue_dequeue(queue_t* queue) {
	if (queue == NULL)
		return NULL;

	if (queue->head == NULL)
		return NULL;

	queue_node_t* node = queue->head;
	queue->head = node->next;

	void* data = node->data;
	queue_node_free(node);

	queue->length--;

	return data;
}

bool queue_is_empty(queue_t* queue) {
	return queue->length == 0;
}

void queue_empty(queue_t* queue) {
	if (queue == NULL)
		return;

	queue_node_t* node = queue->head;
	queue_node_t* next = NULL;
	while (node != NULL) {
		next = node->next;
		free(node);
		node = next;
	}

	queue->length = 0;
}

void queue_free(queue_t* queue) {
	queue_empty(queue);
}
