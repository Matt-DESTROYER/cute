#include "dependency_graph.h"

#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include "./tmp/semver.h"
#include "./tmp/cute-version.h"

#include "tools/list/list.h"

// match dependencies by package
bool dependency_equal(void* dep1, void* dep2) {
	dependency_t* d1 = (dependency_t*)dep1;
	dependency_t* d2 = (dependency_t*)dep2;
	return strcmp(d1->node->package, d2->node->package);
}

dependency_graph_node_t dependency_graph_node_new(const char* package) {
	return (dependency_graph_node_t){
		.package = package,

		.dependencies = list_new(dependency_equal),

		.resolved = false,
		.version = semver_new()
	};
}

dependency_t dependency_new() {
	return (dependency_t){
		.node = NULL,
		.requirement = cute_version_new()
	};
}

dependency_graph_t dependency_graph_new() {
	return (dependency_graph_t){
		.dependencies = list_new(dependency_equal)
	};
}

dependency_register_node_t* dependency_register_node(dependency_graph_t* graph, const char* package) {
	if (graph == NULL || package == NULL)
		return NULL;

	dependency_graph_node_t* node = (dependency_graph_node_t*)malloc(sizeof (dependency_graph_node_t));
	if (node == NULL)
		return NULL;
	*node = dependency_graph_node_new(package);

	dependency_register_node_t* registration = (dependency_register_node_t*)malloc(sizeof(dependency_register_node_t));
	if (registration == NULL)
		return NULL;

	registration->node = node;
	registration->id = graph->node_register.length;
	list_append(&graph->node_register, registration);

	return registration;
}

dependency_graph_add_package_result_t dependency_graph_add_package(dependency_graph_t* graph, const char* package) {
	if (graph == NULL || package == NULL)
		return (dependency_graph_add_package_result_t){
			.success = false,
			.id = 0
		};

	list_iter_t reg_iter = list_iter(&graph->node_register);
	while (!list_iter_finished(&reg_iter)) {
		if (
			strcmp(
				package,
				((dependency_register_node_t*)list_iter_data(&reg_iter))->node->package
			) == 0
		)
			return (dependency_graph_add_package_result_t){
				.success = true,
				.id = ((dependency_register_node_t*)list_iter_data(&reg_iter))->id
			};

		list_iter_next(&reg_iter);
	}

	return (dependency_graph_add_package_result_t){
		.success = true,
		.id = dependency_register_node(graph, package)->id
	};
}
