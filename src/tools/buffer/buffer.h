#ifndef BUFFER_H
#define BUFFER_H

#include <stddef.h>
#include <stdbool.h>

typedef struct buffer {
	char* buff;
	size_t total_size;
	size_t used_size;
} buffer_t;

buffer_t buffer_new(void);
bool buffer_append(buffer_t* buffer, char* data, size_t size);
char* buffer_data(buffer_t* buffer);
size_t buffer_size(buffer_t* buffer);
void buffer_clean(buffer_t* buffer);

#endif
