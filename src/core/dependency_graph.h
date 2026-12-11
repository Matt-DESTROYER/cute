#ifndef DEPENDENCY_TREE_H
#define DEPENDENCY_TREE_H

#include <semver.h>
#include <cute-version.h>

#include "../tools/list/list.h"

#include <stddef.h>

typedef struct dependency_graph_node {
	const char* package;
	list_t/*<semver_t>*/ available_versions;
	list_t/*<size_t>*/ dependencies;

	bool resolved;
	semver_t version;
} dependency_graph_node_t;

typedef struct dependency {
	dependency_graph_node_t* node;
	cute_version_t requirement;
} dependency_t;

typedef struct dependency_register_node {
	size_t id;
	dependency_graph_node_t* node;
} dependency_register_node_t;

typedef struct dependency_graph {
	// an array-like list of every registered node (to quickly find and add nodes)
	list_t/*<dependency_register_node_t>*/ node_register;
	// every root dependency (this is where the graph is built from)
	list_t/*<dependency_t>*/ dependencies;
} dependency_graph_t;

typedef struct dependency_graph_add_package_result {
	bool success;
	size_t id;
} dependency_graph_add_package_result_t;

dependency_graph_t dependency_graph_new();
dependency_graph_add_package_result_t dependency_graph_add_package(
	dependency_graph_t* graph,
	const char* package,
	const char* deps[],
	const char* reqs[],
	size_t dep_count
);

#endif
