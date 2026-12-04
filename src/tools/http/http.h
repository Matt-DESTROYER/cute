#ifndef HTTP_H
#define HTTP_H

#include <stddef.h>
#include <stdbool.h>

typedef struct http_buffer {
	char* buffer;
	size_t size;
} http_buffer_t;

typedef struct http_header {
	const char* name;
	const char* value;
} http_header_t;

typedef struct http_headers {
	const http_header_t* items;
	size_t count;
} http_headers_t;

http_headers_t http_headers_impl(const http_header_t* items, size_t count);
#define http_headers_init(headers) \
	http_headers_init_impl(headers, )

typedef struct http_result {
	bool request_sent;
	size_t http_code;

	http_buffer_t data;
} http_result_t;

void http_result_cleanup(http_result_t* result);


http_result_t http_get(const char* url, http_headers_t headers);

#endif
