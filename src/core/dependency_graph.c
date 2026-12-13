#include "dependency_graph.h"

#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <semver.h>
#include <cute-version.h>

#include "../tools/tools.h"
#include "../tools/list/list.h"
#include "../tools/queue/queue.h"

// match dependencies by package
bool dependency_equal(void* dep1, void* dep2) {
	dependency_t* d1 = (dependency_t*)dep1;
	dependency_t* d2 = (dependency_t*)dep2;
	return strcmp(d1->node->package, d2->node->package) == 0;
}

bool bool_strcmp(void* x, void* y) {
	return strcmp((char*)x, (char*)y) == 0;
}

dependency_node_t dependency_graph_node_new(char* package) {
	return (dependency_node_t){
		.package = package,
		.available_versions = list_new(NULL),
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
		.node_register = list_new(NULL),
		.dependencies = list_new(dependency_equal)
	};
}

dependency_register_node_t* dependency_register_node(dependency_graph_t* graph, char* package) {
	if (graph == NULL || package == NULL)
		return NULL;

	dependency_node_t* node = (dependency_node_t*)malloc(sizeof (dependency_node_t));
	if (node == NULL)
		return NULL;
	*node = dependency_graph_node_new(package);

	dependency_register_node_t* registration = (dependency_register_node_t*)malloc(sizeof(dependency_register_node_t));
	if (registration == NULL) {
		free(node->package);
		free(node);
		return NULL;
	}

	registration->node = node;

	registration->id = graph->node_register.length;
	list_append(&graph->node_register, registration);

	return registration;
}

dependency_iter_t dependency_graph_iter(dependency_graph_t* graph) {
	dependency_iter_t iter = (dependency_iter_t){
		.deps = queue_new()
	};

	if (graph == NULL)
		return iter;

	list_iter_t dep_iter = list_iter(&graph->dependencies);
	while (!list_iter_finished(&dep_iter)) {
		queue_enqueue(&iter.deps, list_iter_data(&dep_iter));
		list_iter_next(&dep_iter);
	}

	return iter;
}

dependency_t* dependency_graph_iter_next(dependency_iter_t* iter) {
	if (iter == NULL || queue_is_empty(&iter->deps))
		return NULL;
	return queue_dequeue(&iter->deps);
}

bool dependency_graph_iter_finished(dependency_iter_t* iter) {
	if (iter == NULL)
		return false;
	return queue_is_empty(&iter->deps);
}

dependency_iter_t dependency_node_iter(dependency_node_t* node) {
	if (node == NULL)
		return (dependency_iter_t){
			.deps = queue_new()
		};
	
	dependency_iter_t iter = (dependency_iter_t){
		.deps = queue_new()
	};

	list_iter_t dep_iter = list_iter(&node->dependencies);
	while (!list_iter_finished(&dep_iter)) {
		queue_enqueue(&iter.deps, list_iter_data(&dep_iter));

		list_iter_next(&dep_iter);
	}

	return iter;
}

dependency_t* dependency_node_iter_next(dependency_iter_t* iter) {
	if (iter == NULL || queue_is_empty(&iter->deps))
		return NULL;
	return queue_dequeue(&iter->deps);
}

bool dependency_node_iter_finished(dependency_iter_t* iter) {
	if (iter == NULL)
		return false;
	return queue_is_empty(&iter->deps);
}

bool dependency_graph_add_root_dependency(
	dependency_graph_t* graph,
	const char* package,
	const char* requirement
) {
	if (graph == NULL || package == NULL
			|| requirement == NULL )
		return false;

	dependency_node_t* node = NULL;

	list_iter_t iter = list_iter(&graph->node_register);
	while (!list_iter_finished(&iter)) {
		dependency_register_node_t* reg = (dependency_register_node_t*)list_iter_data(&iter);

		if (strcmp(reg->node->package, package) == 0) {
			node = reg->node;
			break;
		}

		list_iter_next(&iter);
	}

	if (node == NULL)
		return false;

	dependency_t* edge = malloc(sizeof(dependency_t));
	if (edge == NULL)
		return false;

	*edge = dependency_new();
	edge->node = node;

	cute_version_parse_status_t status = cute_version_parse(requirement, strlen(requirement), &edge->requirement);

	if (status != CUTE_VERSION_VALID) {
		free(edge);
		return false;
	}

	if (!list_append(&graph->dependencies, edge)) {
		free(edge);
		return false;
	}

	return true;
}

dependency_result_t dependency_graph_add_package(
	dependency_graph_t* graph,
	const char* package,
	list_t/*<char*>*/ deps,
	list_t/*<char*>*/ reqs
) {
	if (graph == NULL || package == NULL)
		return (dependency_result_t){
			.success = false,
			.id = 0
		};

	dependency_register_node_t* node = NULL;

	list_t already_registered = list_new(bool_strcmp);

	// check if node is already registered
	list_iter_t reg_iter = list_iter(&graph->node_register);
	while (!list_iter_finished(&reg_iter)) {
		dependency_register_node_t* reg_node = (dependency_register_node_t*)list_iter_data(&reg_iter);

		if (node == NULL
				&& strcmp(package, reg_node->node->package) == 0) {
			node = reg_node;
		} else {
			list_iter_t registered_deps_iter = list_iter(&deps);
			while (!list_iter_finished(&registered_deps_iter)) {
				char* dep = (char*)list_iter_data(&registered_deps_iter);
				if (strcmp(dep, reg_node->node->package) == 0) {
					list_append(&already_registered, dep);
					break;
				}

				list_iter_next(&registered_deps_iter);
			}
		}

		list_iter_next(&reg_iter);
	}

	// register everything not yet registered
	if (node == NULL) {
		char* owned = format("%s", package);
		node = dependency_register_node(graph, owned);
	}

	list_iter_t deps_iter = list_iter(&deps);
	while (!list_iter_finished(&deps_iter)) {
		char* dep = (char*)list_iter_data(&deps_iter);
		if (!list_contains(&already_registered, dep)) {
			char* owned = format("%s", dep);
			dependency_register_node(graph, owned);
		}

		list_iter_next(&deps_iter);
	}

	list_free(&already_registered);

	// now we need to add edges to the graph where neccessary
	// we need to find every dep
	reg_iter = list_iter(&graph->node_register);
	while (!list_iter_finished(&reg_iter)) {
		// figure out if the current node is a dependency
		dependency_node_t* current_node = NULL;

		list_iter_t candidate_deps_iter = list_iter(&deps);
		list_iter_t reqs_iter = list_iter(&reqs);
		while (!list_iter_finished(&candidate_deps_iter)) {
			dependency_node_t* temp_node = ((dependency_register_node_t*)list_iter_data(&reg_iter))->node;
			char* dep = (char*)list_iter_data(&candidate_deps_iter);
			if (strcmp(dep, temp_node->package) == 0) {
				current_node = temp_node;
				break;
			}

			list_iter_next(&candidate_deps_iter);
			list_iter_next(&reqs_iter);
		}

		char* req = (char*)list_iter_data(&reqs_iter);

		// if this is a dependency
		if (current_node != NULL) {
			// create an edge
			dependency_t* edge = (dependency_t*)malloc(sizeof(dependency_t));
			*edge = dependency_new();
			edge->node = current_node;

			cute_version_parse_status_t status = cute_version_parse(req, strlen(req), &edge->requirement);
			if (status != CUTE_VERSION_VALID) {
				// TODO: dunno ATP, this can either be fatal, or we can attempt to just install latest version
				return (dependency_result_t){
					.success = false,
					.id = node->id
				};
			}

			// add the edge to this nodes dependencies
			dependency_node_t* actual_node = node->node;
			list_append(&actual_node->dependencies, edge);
		}

		list_iter_next(&reg_iter);
	}

	return (dependency_result_t){
		.success = true,
		.id = node->id
	};
}

void dependency_graph_free(dependency_graph_t* graph) {
	list_iter_t iter = list_iter(&graph->node_register);
	while (!list_iter_finished(&iter)) {
		dependency_register_node_t* node = (dependency_register_node_t*)list_iter_data(&iter);

		free(node->node->package);

		list_free(&node->node->available_versions);
		list_free(&node->node->dependencies);
		semver_free(&node->node->version);

		list_iter_next(&iter);
	}

	list_free(&graph->node_register);
}
