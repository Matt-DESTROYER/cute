#include "../tmp/file-io.h"
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <ctype.h>
#include <string.h>

#include "../tools/tools.h"
#include "../tools/process/process.h"
#include "../tools/list/list.h"
#include "fetch.h"
#include "../error.h"

#include "test.h"

bool test_name_eq(void* x, void* y) {
	return strcmp((char*)x, (char*)y) == 0;
}

bool valid_test_name(const char* name) {
	for (size_t i = 0; name[i] != '\0'; i++) {
		if (!isalnum((unsigned char)name[i])
				&& name[i] != '_'
				&& name[i] != '-'
				&& name[i] != '.'
				&& name[i] != '/')
			return false;
	}

	return name[0] != '\0';
}

cute_error_t test(int argc, char* argv[]) {
	bool release = false;
	list_t tests = list_new(test_name_eq);
	for (int i = 2; i < argc; i++) {
		if (argv[i][0] != '-') {
			if (!valid_test_name(argv[i])) {
				list_free(&tests);
				return (cute_error_t){
					.status_code = CUTE_ERROR_INVALID_ARGUMENT,
					.message = "Invalid test name."
				};
			}
			if (!list_append(&tests, argv[i])) {
				list_free(&tests);
				return (cute_error_t){
					.status_code = CUTE_ERROR_OUT_OF_MEMORY,
					.message = "Failed to append test case."
				};
			}
		} else if (strcmp(argv[i], "--release") == 0) {
			release = true;
		} else {
			list_free(&tests);
			return (cute_error_t){
				.status_code = CUTE_ERROR_INVALID_FLAG,
				.message = "Invalid argument found."
			};
		}
	}

	char* project_root = file_root_by_file("Cute.ini");
	if (project_root == NULL)
		return (cute_error_t){
			.status_code = CUTE_ERROR_INVALID_ARGUMENT,
			.message = "Not within a Cute package."
		};

	printf("Fetching dependencies...\n");

	char* cute_ini = format("%s/Cute.ini", project_root);
	cute_error_t fetch_error = fetch_packages_from_ini(cute_ini);
	free(cute_ini);
	if (fetch_error.status_code != CUTE_SUCCESS) {
		free(project_root);
		return fetch_error;
	}

	process_result_t result;

	process_options_t configure = {
		.executable = "cmake",
		.arguments = PROCESS_ARGS(
			"-S", ".",
			"-B", "build",
			release
				? "-DCMAKE_BUILD_TYPE=Release"
				: "-DCMAKE_BUILD_TYPE=Debug",
			"-DBUILD_TESTING=ON"
		),
		.working_directory = project_root
	};

	if (process_runv(&configure, &result) != PROCESS_SUCCESS
			|| !result.exited
			|| result.exit_code != 0) {
		free(project_root);
		return (cute_error_t){
			.status_code = CUTE_ERROR_BUILD,
			.message = "CMake configuration error!"
		};
	}

	process_options_t build = {
		.executable = "cmake",
		.arguments = PROCESS_ARGS(
			"--build", "build",
			"--config", release
				? "Release"
				: "Debug"
		),
		.working_directory = project_root
	};

	if (process_runv(&build, &result) != PROCESS_SUCCESS
			|| !result.exited
			|| result.exit_code != 0) {
		free(project_root);
		return (cute_error_t){
			.status_code = CUTE_ERROR_BUILD,
			.message = "CMake build error!"
		};
	}

	const char* test_args[5];
	size_t arg_count = 0;

	test_args[arg_count] = "--output-on-failure";
	arg_count++;
	test_args[arg_count] = "--no-tests=error";
	arg_count++;

	char* tests_regex;
	if (tests.length == 0) {
		tests_regex = "";
	} else if (tests.length == 1) {
		tests_regex = format("%s", tests.head->data);
	} else {
		size_t combined_length = 0;
		list_iter_t iter = list_iter(&tests);
		while (!list_iter_finished(&iter)) {
			combined_length += strlen((char*)list_iter_data(&iter));
			list_iter_next(&iter);
		}
	
		char* tests_buffer = (char*)malloc(sizeof(char) * (combined_length + tests.length));
		if (tests_buffer == NULL) {
			list_free(&tests);
			free(project_root);
			return (cute_error_t){
				.status_code = CUTE_ERROR_OUT_OF_MEMORY,
				.message = "Failed to allocate memory to build test string."
			};
		}
		iter = list_iter(&tests);
		size_t tests_buffer_idx = 0;
		while (!list_iter_finished(&iter)) {
			char* buff = (char*)list_iter_data(&iter);
			size_t i = 0;
			for (; buff[i] != '\0'; i++) {
				tests_buffer[tests_buffer_idx + i] = buff[i];
			}
			tests_buffer_idx += i;

			if (iter.current->next != NULL) {
				tests_buffer[tests_buffer_idx] = '|';
				tests_buffer_idx++;
			}

			list_iter_next(&iter);
		}
		tests_buffer[tests_buffer_idx] = '\0';

		tests_regex = format("^(%s)$", tests_buffer);
		free(tests_buffer);
	}

	if (tests.length > 0) {
		test_args[arg_count] = "-R";
		arg_count++;
		test_args[arg_count] = tests_regex;
		arg_count++;
	}

	test_args[arg_count] = NULL;

	char* build_directory = format("%s/build", project_root);

	process_options_t run_tests = {
		.executable = "ctest",
		.arguments = test_args,
		.working_directory = build_directory
	};

	if (process_runv(&run_tests, &result) != PROCESS_SUCCESS
			|| !result.exited
			|| result.exit_code != 0) {
		if (tests.length > 0)
			free(tests_regex);
		list_free(&tests);
		free(build_directory);
		free(project_root);

		return (cute_error_t){
			.status_code = CUTE_ERROR_BUILD,
			.message = "CTest tests error!"
		};
	}

	if (tests.length > 0)
		free(tests_regex);
	list_free(&tests);
	free(build_directory);
	free(project_root);

	return (cute_error_t){
		.status_code = CUTE_SUCCESS,
		.message = "Tests passed!"
	};
}
