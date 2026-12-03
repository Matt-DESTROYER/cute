#include "http.h"

#include <stdlib.h>
#include <curl/curl.h>
#include <curl/easy.h>
#include <string.h>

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

http_get_result_t http_get(const char* url) {
	http_get_result_t result = (http_get_result_t){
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

	result.data.buffer = (char*)malloc(1);
	if (result.data.buffer == NULL) {
		curl_easy_cleanup(curl);
		return result;
	}

	curl_easy_setopt(curl, CURLOPT_URL, url);
	curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, http_get_write_callback);
	curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void*)&result.data);

	curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
	curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 10L);
	curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);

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

void http_get_cleanup(http_get_result_t* result) {
	if (result == NULL)
		return;

	free(result->data.buffer);

	*result = (http_get_result_t){
		.request_sent = false,
		.http_code = 0,
		.data = (http_buffer_t){
			.buffer = NULL,
			.size = 0
		}
	};
}
