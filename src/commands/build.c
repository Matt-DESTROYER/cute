#include <file-io.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "../tools/tools.h"
#include "../tools/process/process.h"
#include "fetch.h"
#include "../core/error.h"

#include "build.h"

#define RELEASE "Release"
#define DEBUG   "Debug"

cute_error_t build(int argc, char* argv[]) {
	bool release = false;
	for (int i = 0; i < argc; i++) {
		if (strcmp(argv[i], "--release") == 0) {
			release = true;
			break;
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

	process_options_t prepare = {
		.executable = "cmake",
		.arguments = PROCESS_ARGS(
			"-S", ".",
			"-B", "build",
			release
				? "-DCMAKE_BUILD_TYPE=Release"
				: "-DCMAKE_BUILD_TYPE=Debug",
			"-DBUILD_TESTING=OFF"
		),
		.working_directory = project_root
	};

	process_result_t result;

	if (process_runv(&prepare, &result) != PROCESS_SUCCESS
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
			"--config", release ? "Release" : "Debug"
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

	free(project_root);

	return (cute_error_t){
		.status_code = CUTE_SUCCESS,
		.message = ""
	};
}

