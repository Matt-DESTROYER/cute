#include <file-io.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "../core/dependency_graph.h"
#include "../tools/tools.h"
#include "../tools/buffer/buffer.h"
#include "../tools/queue/queue.h"
#include "../tools/process/process.h"
#include "../ini/ini.h"
#include "../core/error.h"

#include "fetch.h"

/*
This is some of the most disgusting code I've ever written, and I can't blame
this on AI :/
My goal is getting it to a compilable state again ASAP, then I'll come back
and do some passes to clean it up, although even that may be after working
on the dependency graph and proper dependency resolution.
*/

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

	ini_table_t* project_table = ini_get_table(ini, "project");
	if (project_table == NULL) {
		free(libraries_dir);
		free(project_root);

		ini_cleanup(ini);

		return (cute_error_t){
			.status_code = CUTE_ERROR_CONFIG,
			.message = "Could not read package table in Cute.ini file."
		};
	}

	char* package_name = ini_table_get(project_table, "name");
	char* package_flattened = format("%s", package_name);
	flatten_directory_name(package_flattened);

	ini_table_t* deps_table = ini_get_table(ini, "dependencies");
	ini_table_iter_t deps_iter = ini_table_to_iter(deps_table);

	// TODO: build dependency tree
	// can get versions from git ls-remote --tags --refs https://github.com/<package-name>.git
	// can read deps from https://raw.githubusercontent.com/<package-name>/<package-version>/Cute.ini
	//process_result_t result;

	char* build_dir = format("%s/build", project_root);
	if (!directory_exists(build_dir))
		directory_create(build_dir);

	char* root_cmake_deps_path = format("%s/CuteDependencies.cmake", build_dir);
	free(build_dir);

	file_t root_cmake_deps = file_open(root_cmake_deps_path, WRITE_BINARY);
	free(root_cmake_deps_path);

	file_write(root_cmake_deps, AUTO_GENERATED_HEADER, strlen(AUTO_GENERATED_HEADER));

	buffer_t includes_buff = buffer_new();
	buffer_t link_buff = buffer_new();

	if (deps_iter != NULL) {
		char* link_fmt = "target_link_libraries(%s PRIVATE";
		char* link = format(link_fmt, package_flattened);
		buffer_append(&link_buff, link, strlen(link));
		free(link);
	}
	free(package_flattened);

	// discover root packages
	queue_t/*<char*>*/ packages = queue_new();
	while (deps_iter != NULL) {
		char* dep_name = ini_table_item_key(deps_iter);
		char* dep_name_owned = format("%s", dep_name);

		queue_enqueue(&packages, dep_name_owned);

		// root CuteDependencies.cmake stuff
		char* dep_name_flat = format("%s", dep_name);
		flatten_directory_name(dep_name_flat);
		char* link_entry = format("\t%s\n", dep_name_flat);
		free(dep_name_flat);
		buffer_append(&link_buff, link_entry, strlen(link_entry));
		free(link_entry);

		deps_iter = ini_table_next(deps_iter);

		if (deps_iter == NULL) {
			char* footer = ")\n";
			size_t footer_size = strlen(footer);
			buffer_append(&link_buff, footer, footer_size);
		}
	}

	// create dependency graph
	dependency_graph_t dep_graph = dependency_graph_new();

	// install missing packages, and check for dependencies
	while (!queue_is_empty(&packages)) {
		char* dep_name = queue_dequeue(&packages);
		char* dep_name_flat = format("%s", dep_name);
		flatten_directory_name(dep_name_flat);

		// handle root CuteDependencies stuff
		const char* add_subdir_fmt = "add_subdirectory(\n\
	\"${CMAKE_CURRENT_LIST_DIR}/../.libraries/%s\"\n\
	\"${CMAKE_CURRENT_BINARY_DIR}/_cute/%s\"\n\
)\n";
		char* add_subdir = format(add_subdir_fmt, dep_name_flat, dep_name_flat);
		file_write(root_cmake_deps, add_subdir, strlen(add_subdir));
		free(add_subdir);

		char* include = format("include(\"${CMAKE_CURRENT_LIST_DIR}/../.libraries/%s/CuteDependencies.cmake\")\n", dep_name_flat);
		buffer_append(&includes_buff, include, strlen(include));
		free(include);

		// install package if not currently installed
		char* package_dir = format("%s/%s", libraries_dir, dep_name_flat);
		char* cute_ini_location = format("%s/Cute.ini", package_dir);

		bool cute_ini_exists = file_exists(cute_ini_location);
		if (!cute_ini_exists) {
			printf("Installing %s...\n", dep_name);
			char* repo_url = format("https://github.com/%s.git", dep_name);
			bool res = fetch_package(repo_url, dep_name, libraries_dir, NULL);
			free(repo_url);
			if (!res) {
				fprintf(stderr, "Failed to fetch package...\n");
			}
		}

		ini_t* package_ini = ini_read(cute_ini_location);
		free(cute_ini_location);

		ini_table_t* package_deps_table = ini_get_table(package_ini, "dependencies");
		ini_table_iter_t package_deps_iter = ini_table_to_iter(package_deps_table);

		char* package_cmake_deps_file = format("%s/CuteDependencies.cmake", package_dir);
		free(package_dir);
		file_t cmake_deps = file_open(package_cmake_deps_file, WRITE_BINARY);
		free(package_cmake_deps_file);

		file_write(cmake_deps, AUTO_GENERATED_HEADER, strlen(AUTO_GENERATED_HEADER));

		if (package_deps_iter != NULL) {
			char* link_statement = format("target_link_libraries(%s PUBLIC\n", dep_name_flat);
			file_write(cmake_deps, link_statement, strlen(link_statement));
			free(link_statement);
		}
		free(dep_name_flat);

		list_t package_deps = list_new(NULL);
		list_t package_reqs = list_new(NULL);

		while (package_deps_iter != NULL) {
			char* package = ini_table_item_key(package_deps_iter);
			char* package_owned = format("%s", package);
			char* package_flat = format("%s", package);
			flatten_directory_name(package_flat);

			list_append(&package_deps, package_owned);

			char* version_restraint = ini_table_item_value(package_deps_iter);
			char* version_restraint_owned = format("%s", version_restraint);
			list_append(&package_reqs, version_restraint_owned);

			char* link_entry = format("\t%s\n", package_flat);
			free(package_flat);
			file_write(cmake_deps, link_entry, strlen(link_entry));
			free(link_entry);

			if (!queue_enqueue(&packages, package_owned)) {
				free(package_owned);
			}

			package_deps_iter = ini_table_next(package_deps_iter);

			if (package_deps_iter == NULL) {
				const char* finisher = ")\n";
				file_write(cmake_deps, finisher, strlen(finisher));
			}
		}

		dependency_graph_add_package(&dep_graph, dep_name, package_deps, package_reqs);
		free(dep_name);

		list_free(&package_reqs);
		list_free(&package_deps);

		file_close(cmake_deps);

		ini_cleanup(package_ini);
	}

	// now we need to go back and specify which deps are root deps
	ini_table_iter_t root_deps_iter = ini_table_to_iter(deps_table);
	while (root_deps_iter != NULL) {
		char* package = ini_table_item_key(root_deps_iter);
		char* requirement = ini_table_item_value(root_deps_iter);

		if (!dependency_graph_add_root_dependency(&dep_graph, package, requirement)) {
			fprintf(stderr, "Failed to add root dependency: %s\n", package);
		}

		root_deps_iter = ini_table_next(root_deps_iter);
	}
	
	// test exploration of dep graph
	queue_t flattened_deps = queue_new();
	dependency_iter_t dep_graph_iter = dependency_graph_iter(&dep_graph);
	while (!dependency_graph_iter_finished(&dep_graph_iter)) {
		dependency_t* dep = dependency_graph_iter_next(&dep_graph_iter);

		printf("root dep %s\n", dep->node->package);

		queue_enqueue(&flattened_deps, dep);
	}
	while (!queue_is_empty(&flattened_deps)) {
		dependency_t* dep = queue_dequeue(&flattened_deps);

		dependency_iter_t dep_node_iter = dependency_node_iter(dep->node);
		while (!dependency_node_iter_finished(&dep_node_iter)) {
			dependency_t* dep_dep = dependency_node_iter_next(&dep_node_iter);

			printf("%s -> %s\n", dep->node->package, dep_dep->node->package);
		}
	}

	dependency_graph_free(&dep_graph);

	file_write(root_cmake_deps, buffer_data(&includes_buff), buffer_size(&includes_buff));
	file_write(root_cmake_deps, buffer_data(&link_buff), buffer_size(&link_buff));
	file_close(root_cmake_deps);

	buffer_clean(&link_buff);
	buffer_clean(&includes_buff);

	free(libraries_dir);
	free(project_root);

	ini_cleanup(ini);

	return (cute_error_t){
		.status_code = CUTE_SUCCESS,
		.message = ""
	};
}
