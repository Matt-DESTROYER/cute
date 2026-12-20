#include <file-io.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <curl/curl.h>

#include "core/version.h"
#include "core/error.h"

#include "tools/git/git.h"
#include "tools/tools.h"

#include "commands/new.h"
#include "commands/add.h"
#include "commands/update.h"
#include "commands/build.h"
#include "commands/test.h"
#include "commands/fetch.h"
#include "commands/clean.h"
#include "commands/version.h"

int main(int argc, char* argv[]) {
	if (argc == 1) {
		printf("No arguments supplied... doing nothing!\n");
		return EXIT_SUCCESS;
	}

	CURLcode curl_res = curl_global_init(CURL_GLOBAL_ALL);
	if (curl_res != CURLE_OK) {
		printf("Failed to initialise CURL...");
		return EXIT_FAILURE;
	}

	if (!cute_git_init()) {
		printf("Failed to initialise libgit2...");
		curl_global_cleanup();
		return EXIT_FAILURE;
	}

	// handle actual command
	cute_error_t err;
	if (strcmp(argv[1], "--version") == 0) {
		printf("%s\n", VERSION);

		err = (cute_error_t){
			.status_code = CUTE_SUCCESS,
			.message = ""
		};
	} else if (strcmp(argv[1], "version") == 0) {
		err = check_version();
	} else if (strcmp(argv[1], "new") == 0) {
		err = new_project(argc, argv);
	} else if (strcmp(argv[1], "add") == 0) {
		err = add_package(argc, argv);
	} else if (strcmp(argv[1], "remove") == 0) {
		// TODO
		printf("Not yet implemented...\n");

		err = (cute_error_t){
			.status_code = CUTE_SUCCESS,
			.message = ""
		};
	} else if (strcmp(argv[1], "update") == 0) {
		err = update_packages(argc, argv);
	} else if (strcmp(argv[1], "clean") == 0) {
		err = clean();
	} else if (strcmp(argv[1], "build") == 0) {
		err = build(argc, argv);
	} else if (strcmp(argv[1], "test") == 0) {
		err = test(argc, argv);
	} else if (strcmp(argv[1], "fetch") == 0) {
		char* project_root = file_root_by_file("Cute.ini");
		if (project_root == NULL) {
			curl_global_cleanup();
			printf("Not a Cute project...\n");
			return EXIT_SUCCESS;
		}

		printf("Fetching dependencies...\n");
		char* cute_ini = format("%s/Cute.ini", project_root);
		err = fetch_packages_from_ini(cute_ini);
		free(cute_ini);
	} else {
		printf("Unknown argument supplied... doing nothing!\n");

		err = (cute_error_t){
			.status_code = CUTE_SUCCESS,
			.message = ""
		};
	}

	cute_git_shutdown();
	curl_global_cleanup();

	if (err.status_code != CUTE_SUCCESS) {
		printf("Error: %s\n", err.message);

		return EXIT_FAILURE;
	}

	return EXIT_SUCCESS;
}
