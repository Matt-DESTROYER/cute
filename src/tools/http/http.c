#include "http.h"

#include <stdlib.h>
#include <curl/curl.h>
#include <curl/easy.h>
#include <string.h>

http_headers_t http_headers_impl(const http_header_t* items, size_t count) {
	return (http_headers_t){
		.items = items,
		.count = count
	};
}

void http_result_cleanup(http_result_t* result) {
	if (result == NULL)
		return;

	free(result->data.buffer);

	*result = (http_result_t){
		.request_sent = false,
		.http_code = 0,
		.data = (http_buffer_t){
			.buffer = NULL,
			.size = 0
		}
	};
}

static size_t http_get_write_callback(void* contents, size_t size, size_t nmemb, void* http_buffer) {
	size_t total_bytes = size * nmemb;
	http_buffer_t* data = (http_buffer_t*)http_buffer;

	char* ptr = (char*)realloc(data->buffer, data->size + total_bytes + 1);
	if (!ptr)
		return 0;

	data->buffer = ptr;
	memcpy(&(data->buffer[data->size]), contents, total_bytes);
	data->size += total_bytes;
	data->buffer[data->size] = '\0';

	return total_bytes;
}

http_result_t http_get(const char* url, http_headers_t headers) {
	http_result_t result = (http_result_t){
		.request_sent = false,
		.http_code = 0,
		.data = (http_buffer_t){
			.buffer = NULL,
			.size = 0
		}
	};

	CURL* curl = curl_easy_init();
	if (curl == NULL)
		return result;

	result.data.buffer = (char*)malloc(sizeof(char));
	if (result.data.buffer == NULL) {
		curl_easy_cleanup(curl);
		return result;
	}

	// TODO: move this into http_headers, this doesn't need to be here
	// also enables http_headers_add later
	struct curl_slist* curl_headers = NULL;
	for (size_t i = 0; i < headers.count; i++) {
		const char* name = headers.items[i].name;
		const char* value = headers.items[i].value;

		if (name == NULL || value == NULL
				|| strchr(name, '\r') != NULL || strchr(name, '\n') != NULL
				|| strchr(value, '\r') != NULL || strchr(value, '\n') != NULL) {
			curl_easy_cleanup(curl);
			free(result.data.buffer);
			return result;
		}

		size_t name_length = strlen(name);
		size_t value_length = strlen(value);

		char* header = (char*)malloc(sizeof(char) * (name_length + value_length + 3));
		if (header == NULL) {
			curl_easy_cleanup(curl);
			free(result.data.buffer);
			return result;
		}

		memcpy(header, name, name_length);
		header[name_length] = ':';
		header[name_length + 1] = ' ';
		memcpy((char*)(header + name_length + 2), value, value_length);
		header[name_length + value_length + 2] = '\0';

		struct curl_slist* new_headers = curl_slist_append(curl_headers, header);
		free(header);

		if (new_headers == NULL) {
			curl_easy_cleanup(curl);
			free(result.data.buffer);
			return result;
		}

		curl_headers = new_headers;
	}

	curl_easy_setopt(curl, CURLOPT_URL, url);
	curl_easy_setopt(curl, CURLOPT_HTTPHEADER, curl_headers);
	curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, http_get_write_callback);
	curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void*)&result.data);

	curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
	curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 10L);
	curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);

	curl_slist_free_all(curl_headers);

	CURLcode curl_result = curl_easy_perform(curl);
	if (curl_result != CURLE_OK) {
		curl_easy_cleanup(curl);
		free(result.data.buffer);
		return result;
	}

	result.request_sent = true;

	long http_code = 0;
	curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);
	result.http_code = (size_t)http_code;

	curl_easy_cleanup(curl);

	if (result.data.size == 0) {
		free(result.data.buffer);
		result.data.buffer = NULL;
	}

	return result;
}
