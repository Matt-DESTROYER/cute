#include "dependency_graph.h"

#include <stdbool.h>
#include <string.h>

#include "tools/list.h"
#include "tools/queue.h"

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

// WIP
void dependency_graph_add_dep(dependency_graph_t* graph, const char* package, const char* deps[], size_t dep_count) {
	// BFS to locate node if pre-existing
	/*
	queue_t deps_to_search;

	list_t* dependencies = graph->dependencies;
	list_iter_t deps_iter = list_iter(dependencies);

	while (!list_iter_finished(&deps_iter)) {
		dependency_graph_node_t* node = list_iter_data(&deps_iter);
		if (strcmp(node->package, package)) {
			return;
		}

		list_iter_next(&deps_iter);
	}
	*/
}
