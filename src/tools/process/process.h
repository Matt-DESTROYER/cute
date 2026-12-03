#ifndef PROCESS_H
#define PROCESS_H

#include <stdbool.h>

typedef enum {
	PROCESS_SUCCESS = 0,
	PROCESS_ERROR_INVALID_ARGUMENT,
	PROCESS_ERROR_OUT_OF_MEMORY,
	PROCESS_ERROR_SPAWN,
	PROCESS_ERROR_WAIT
} process_error_t;

typedef struct {
	int exit_code;
	int system_error;

	bool exited;
	bool signaled;
	int signal;
} process_result_t;

typedef struct {
	const char* executable;
	const char* const* arguments;
	const char* working_directory;
} process_options_t;

#define PROCESS_ARGS(...) \
	((const char* const[]){ __VA_ARGS__, NULL })

process_error_t process_runv(const process_options_t* options, process_result_t* result);

#endif
