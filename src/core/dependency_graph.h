#ifndef DEPENDENCY_TREE_H
#define DEPENDENCY_TREE_H

#include <semver.h>
#include <cute-version.h>

#include "../tools/list/list.h"
#include "../tools/queue/queue.h"

#include <stddef.h>
#include <stdbool.h>

typedef struct dependency_node {
	char* package;
	list_t/*<semver_t>*/ available_versions;
	list_t/*<dependency_t>*/ dependencies;

	bool resolved;
	semver_t version;
} dependency_node_t;

typedef struct dependency {
	dependency_node_t* node;
	cute_version_t requirement;
} dependency_t;

typedef struct dependency_register_node {
	size_t id;
	dependency_node_t* node;
} dependency_register_node_t;

typedef struct dependency_graph {
	// an array-like list of every registered node (to quickly find and add nodes)
	list_t/*<dependency_register_node_t>*/ node_register;
	list_t/*<dependency_t>*/ dependencies;
} dependency_graph_t;

typedef struct dependency_result {
	bool success;
	size_t id;
} dependency_result_t;

typedef struct dependency_iter {
	queue_t deps;
} dependency_iter_t;

dependency_iter_t dependency_graph_iter(dependency_graph_t* graph);
dependency_t* dependency_graph_iter_next(dependency_iter_t* iter);
bool dependency_graph_iter_finished(dependency_iter_t* iter);

dependency_iter_t dependency_node_iter(dependency_node_t* graph);
dependency_t* dependency_node_iter_next(dependency_iter_t* iter);
bool dependency_node_iter_finished(dependency_iter_t* iter);

dependency_graph_t dependency_graph_new();
bool dependency_graph_add_root_dependency(
	dependency_graph_t* graph,
	const char* package,
	const char* requirement
);
dependency_result_t dependency_graph_add_package(
	dependency_graph_t* graph,
	const char* package,
	list_t/*<char*>*/ deps,
	list_t/*<char*>*/ reqs
);
void dependency_graph_free(dependency_graph_t* graph);

#endif
