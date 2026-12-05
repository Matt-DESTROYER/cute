
#include "process.h"

#include <stdlib.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#ifdef _WIN32

#include <windows.h>
#include <wchar.h>

static wchar_t* utf8_to_wide(const char* string) {
	if (string == NULL)
		return NULL;

	int length = MultiByteToWideChar(
		CP_UTF8,
		MB_ERR_INVALID_CHARS,
		string,
		-1,
		NULL,
		0
	);

	if (length == 0)
		return NULL;

	wchar_t* result = (wchar_t*)malloc((size_t)length * sizeof(wchar_t));

	if (result == NULL)
		return NULL;

	if (MultiByteToWideChar(
			CP_UTF8,
			MB_ERR_INVALID_CHARS,
			string,
			-1,
			result,
			length
		) == 0) {
		free(result);
		return NULL;
	}

	return result;
}

static bool append_wide(
	wchar_t** buffer,
	size_t* length,
	size_t* capacity,
	const wchar_t* string,
	size_t string_length
)
{
	if (string_length > SIZE_MAX - *length - 1)
		return false;

	size_t required = *length + string_length + 1;

	if (required > *capacity) {
		size_t new_capacity = *capacity ? *capacity : 64;

		while (new_capacity < required) {
			if (new_capacity > SIZE_MAX / 2)
				return false;

			new_capacity *= 2;
		}

		wchar_t* new_buffer = realloc(
			*buffer,
			new_capacity * sizeof(wchar_t)
		);

		if (new_buffer == NULL)
			return false;

		*buffer = new_buffer;
		*capacity = new_capacity;
	}

	memcpy(
		*buffer + *length,
		string,
		string_length * sizeof(wchar_t)
	);

	*length += string_length;
	(*buffer)[*length] = '\0';

	return true;
}

static bool append_argument(
	wchar_t** buffer,
	size_t* length,
	size_t* capacity,
	const wchar_t* argument
) {
	bool needs_quotes = argument[0] == '\0'
		|| wcspbrk(argument, L" \t\n\v\"") != NULL;

	if (!needs_quotes) {
		return append_wide(
			buffer,
			length,
			capacity,
			argument,
			wcslen(argument)
		);
	}

	if (!append_wide(buffer, length, capacity, L"\"", 1))
		return false;

	const wchar_t* cursor = argument;

	while (*cursor != '\0') {
		size_t backslashes = 0;

		while (*cursor == '\\') {
			++backslashes;
			++cursor;
		}

		if (*cursor == '"') {
			for (size_t i = 0; i < backslashes * 2 + 1; ++i) {
				if (!append_wide(buffer, length, capacity, L"\\", 1))
					return false;
			}

			if (!append_wide(buffer, length, capacity, L"\"", 1))
				return false;

			++cursor;
		} else if (*cursor == '\0') {
			for (size_t i = 0; i < backslashes * 2; ++i) {
				if (!append_wide(buffer, length, capacity, L"\\", 1))
					return false;
			}

			break;
		} else {
			for (size_t i = 0; i < backslashes; ++i) {
				if (!append_wide(buffer, length, capacity, L"\\", 1))
					return false;
			}

			if (!append_wide(buffer, length, capacity, cursor, 1))
				return false;

			++cursor;
		}
	}

	return append_wide(buffer, length, capacity, L"\"", 1);
}

static wchar_t* build_command_line(
	const wchar_t* executable,
	const char* const* arguments
)
{
	wchar_t* buffer = NULL;
	size_t length = 0;
	size_t capacity = 0;

	if (!append_argument(&buffer, &length, &capacity, executable)) {
		free(buffer);
		return NULL;
	}

	if (arguments != NULL) {
		for (size_t i = 0; arguments[i] != NULL; ++i) {
			wchar_t* argument = utf8_to_wide(arguments[i]);

			if (argument == NULL) {
				free(buffer);
				return NULL;
			}

			bool success =
				append_wide(&buffer, &length, &capacity, L" ", 1)
				&& append_argument(
					&buffer, &length, &capacity, argument
				);

			free(argument);

			if (!success) {
				free(buffer);
				return NULL;
			}
		}
	}

	return buffer;
}

static process_error_t process_run(
	const process_options_t* options,
	process_result_t* result
)
{
	wchar_t* executable = utf8_to_wide(options->executable);

	if (executable == NULL) {
		DWORD error = GetLastError();
		(void)error;
		return PROCESS_ERROR_INVALID_ARGUMENT;
	}

	wchar_t* command_line = build_command_line(
		executable,
		options->arguments
	);

	if (command_line == NULL) {
		free(executable);
		return PROCESS_ERROR_OUT_OF_MEMORY;
	}

	wchar_t* working_directory = NULL;

	if (options->working_directory != NULL) {
		working_directory = utf8_to_wide(options->working_directory);

		if (working_directory == NULL) {
			free(command_line);
			free(executable);
			return PROCESS_ERROR_INVALID_ARGUMENT;
		}
	}

	STARTUPINFOW startup_info = {0};
	PROCESS_INFORMATION process_info = {0};

	startup_info.cb = sizeof(startup_info);

	startup_info.dwFlags |= STARTF_USESTDHANDLES;

	startup_info.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
	startup_info.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
	startup_info.hStdError = GetStdHandle(STD_Error_HANDLE);

	BOOL created = CreateProcessW(
		executable,
		command_line,
		NULL,
		NULL,
		TRUE,
		0,
		NULL,
		working_directory,
		&startup_info,
		&process_info
	);

	DWORD create_error = created ? ERROR_SUCCESS : GetLastError();

	free(working_directory);
	free(command_line);
	free(executable);

	if (!created) {
		result->system_error = (int)create_error;
		return PROCESS_ERROR_SPAWN;
	}

	DWORD wait_result = WaitForSingleObject(
		process_info.hProcess,
		INFINITE
	);

	if (wait_result != WAIT_OBJECT_0) {
		result->system_error = (int)GetLastError();

		CloseHandle(process_info.hThread);
		CloseHandle(process_info.hProcess);

		return PROCESS_ERROR_WAIT;
	}

	DWORD exit_code;

	if (!GetExitCodeProcess(process_info.hProcess, &exit_code)) {
		result->system_error = (int)GetLastError();

		CloseHandle(process_info.hThread);
		CloseHandle(process_info.hProcess);

		return PROCESS_ERROR_WAIT;
	}

	result->exit_code = (int)exit_code;
	result->exited = true;

	CloseHandle(process_info.hThread);
	CloseHandle(process_info.hProcess);

	return PROCESS_SUCCESS;
}

#else

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

static void report_child_error(int fd, int error)
{
	const char* data = (const char*)&error;
	size_t remaining = sizeof(error);

	while (remaining > 0) {
		ssize_t written = write(fd, data, remaining);

		if (written < 0) {
			if (errno == EINTR)
				continue;

			break;
		}

		data += written;
		remaining -= (size_t)written;
	}

	_exit(127);
}

static int read_child_error(int fd, int* child_error)
{
	char* data = (char*)child_error;
	size_t remaining = sizeof(*child_error);

	while (remaining > 0) {
		ssize_t received = read(fd, data, remaining);

		if (received == 0)
			return remaining == sizeof(*child_error) ? 0 : -1;

		if (received < 0) {
			if (errno == EINTR)
				continue;

			return -1;
		}

		data += received;
		remaining -= (size_t)received;
	}

	return 1;
}

static process_error_t process_run(
	const process_options_t* options,
	process_result_t* result
)
{
	size_t argument_count = 0;

	if (options->arguments != NULL) {
		while (options->arguments[argument_count] != NULL) {
			if (argument_count == SIZE_MAX / sizeof(char*) - 2)
				return PROCESS_ERROR_OUT_OF_MEMORY;

			++argument_count;
		}
	}

	char** argv = malloc((argument_count + 2) * sizeof(char*));

	if (argv == NULL)
		return PROCESS_ERROR_OUT_OF_MEMORY;

	argv[0] = (char*)options->executable;

	for (size_t i = 0; i < argument_count; ++i)
		argv[i + 1] = (char*)options->arguments[i];

	argv[argument_count + 1] = NULL;

	int error_pipe[2];

	if (pipe(error_pipe) != 0) {
		result->system_error = errno;
		free(argv);
		return PROCESS_ERROR_SPAWN;
	}

	int flags = fcntl(error_pipe[1], F_GETFD);

	if (flags < 0
		|| fcntl(error_pipe[1], F_SETFD, flags | FD_CLOEXEC) < 0) {
		result->system_error = errno;

		close(error_pipe[0]);
		close(error_pipe[1]);
		free(argv);

		return PROCESS_ERROR_SPAWN;
	}

	pid_t pid = fork();

	if (pid < 0) {
		result->system_error = errno;

		close(error_pipe[0]);
		close(error_pipe[1]);
		free(argv);

		return PROCESS_ERROR_SPAWN;
	}

	if (pid == 0) {
		close(error_pipe[0]);

		if (options->working_directory != NULL) {
			if (chdir(options->working_directory) != 0)
				report_child_error(error_pipe[1], errno);
		}

		execvp(options->executable, argv);

		report_child_error(error_pipe[1], errno);
	}

	close(error_pipe[1]);

	int child_error = 0;

	int pipe_result = read_child_error(
		error_pipe[0],
		&child_error
	);

	int pipe_error = errno;

	close(error_pipe[0]);
	free(argv);

	if (pipe_result < 0) {
		int status;

		while (waitpid(pid, &status, 0) < 0) {
			if (errno == EINTR)
				continue;

			result->system_error = errno;
			return PROCESS_ERROR_WAIT;
		}

		result->system_error = pipe_error;
		return PROCESS_ERROR_WAIT;
	}

	if (pipe_result > 0) {
		int status;

		while (waitpid(pid, &status, 0) < 0) {
			if (errno == EINTR)
				continue;

			result->system_error = errno;
			return PROCESS_ERROR_WAIT;
		}

		result->system_error = child_error;
		return PROCESS_ERROR_SPAWN;
	}

	int status;

	while (waitpid(pid, &status, 0) < 0) {
		if (errno == EINTR)
			continue;

		result->system_error = errno;
		return PROCESS_ERROR_WAIT;
	}

	if (WIFEXITED(status)) {
		result->exited = true;
		result->exit_code = WEXITSTATUS(status);
	} else if (WIFSIGNALED(status)) {
		result->signaled = true;
		result->signal = WTERMSIG(status);
	}

	return PROCESS_SUCCESS;
}

#endif

process_error_t process_runv(
	const process_options_t* options,
	process_result_t* result
)
{
	if (result == NULL)
		return PROCESS_ERROR_INVALID_ARGUMENT;

	*result = (process_result_t){0};

	if (options == NULL
		|| options->executable == NULL
		|| options->executable[0] == '\0') {
		return PROCESS_ERROR_INVALID_ARGUMENT;
	}

	if (options->arguments != NULL) {
		for (size_t i = 0; options->arguments[i] != NULL; ++i) {
			if (options->arguments[i][0] == '\0') {
				continue;
			}
		}
	}

	return process_run(options, result);
}
