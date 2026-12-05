#include "buffer.h"

#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <stdbool.h>

buffer_t buffer_new() {
	return (buffer_t){
		.buff = NULL,
		.total_size = 0,
		.used_size = 0
	};
}

bool buffer_append(buffer_t* buffer, char* data, size_t size) {
	if (buffer == NULL)
		return false;

	if (buffer->buff == NULL) {
		buffer->buff = (char*)malloc(sizeof(char) * size);
		if (buffer->buff == NULL)
			return false;
		buffer->total_size = size;
	}
	if (buffer->used_size + size > buffer->total_size) {
		size_t new_size = buffer->total_size * 2;
		char* new_buffer = (char*)realloc(buffer->buff, sizeof(char) * new_size);
		if (new_buffer == NULL)
			return false;

		buffer->buff = new_buffer;
		buffer->total_size = new_size;
	}

	memcpy(buffer->buff + buffer->used_size, data, size);
	buffer->used_size += size;

	return true;
}

char* buffer_data(buffer_t* buffer) {
	return buffer->buff;
}

size_t buffer_size(buffer_t* buffer) {
	return buffer->used_size;
}

void buffer_clean(buffer_t* buffer) {
	free(buffer->buff);
	*buffer = buffer_new();
}
