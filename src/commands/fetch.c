#include <file-io.h>
#include <stddef.h>
#include <stdbool.h>
#include <string.h>

#include "../tools/tools.h"
#include "../tools/queue/queue.h"
#include "../tools/process/process.h"
#include "../ini/ini.h"
#include "../error.h"

#include "fetch.h"

cute_error_t fetch_packages_from_ini(const char* ini_path) {
	ini_t* ini;

	char* project_root = file_root_by_file("Cute.ini");
	if (project_root == NULL) {
		return (cute_error_t){
			.status_code = CUTE_ERROR_INVALID_ARGUMENT,
			.message = "Not within a Cute package."
		};
	}

	char* libraries_dir = format("%s/.libraries", project_root);

	if (ini_path == NULL) {
		char* cute_path = format("%s/Cute.ini", project_root);
		ini = ini_read(cute_path);
		free(cute_path);
	} else {
		ini = ini_read(ini_path);
	}

	ini_table_t* deps_table = ini_get_table(ini, "dependencies");
	if (deps_table == NULL) {
		free(libraries_dir);
		free(project_root);

		ini_cleanup(ini);

		return (cute_error_t){
			.status_code = CUTE_SUCCESS,
			.message = ""
		};
	}

	ini_table_iter_t deps_iter = ini_table_to_iter(deps_table);

	// TODO: build dependency tree
	// can get versions from git ls-remote --tags --refs https://github.com/<package-name>.git
	// can read deps from https://raw.githubusercontent.com/<package-name>/<package-version>/Cute.ini
	//process_result_t result;

	// discover root packages
	queue_t/*<char*>*/ packages = queue_new();
	while (deps_iter != NULL) {
		char* package_name = ini_table_item_key(deps_iter);

		queue_enqueue(&packages, package_name);

		deps_iter = ini_table_next(deps_iter);
	}

	// install missing packages, and check for dependencies
	while (!queue_is_empty(&packages)) {
		char* package_name = queue_dequeue(&packages);
		char* package_dir = bounded_strdup(package_name, 0, strlen(package_name));
		flatten_directory_name(package_dir);

		char* cute_ini_location = format("%s/%s/Cute.ini", libraries_dir, package_dir);
		free(package_dir);

		// install package if not currently installed
		bool cute_ini_exists = file_exists(cute_ini_location);
		if (!cute_ini_exists) {
			printf("Installing %s...\n", package_name);
			char* repo_url = format("https://github.com/%s.git", package_name);
			fetch_package(repo_url, package_name, libraries_dir, NULL);
			free(repo_url);
		}

		ini_t* package_ini = ini_read(cute_ini_location);
		free(cute_ini_location);

		ini_table_t* package_deps_table = ini_get_table(package_ini, "dependencies");
		ini_table_iter_t package_deps_iter = ini_table_to_iter(package_deps_table);

		while (package_deps_iter != NULL) {
			char* package = ini_table_item_key(package_deps_iter);

			queue_enqueue(&packages, package);

			package_deps_iter = ini_table_next(package_deps_iter);
		}
	}

	free(libraries_dir);
	free(project_root);

	ini_cleanup(ini);

	return (cute_error_t){
		.status_code = CUTE_SUCCESS,
		.message = ""
	};
}
