#ifndef HTTP_H
#define HTTP_H

#include <stddef.h>
#include <stdbool.h>

typedef struct http_buffer {
	char* buffer;
	size_t size;
} http_buffer_t;

typedef struct http_get_result {
	bool request_sent;
	size_t http_code;

	http_buffer_t data;
} http_get_result_t;

http_get_result_t http_get(const char* url);

void http_get_cleanup(http_get_result_t* result);

#endif
