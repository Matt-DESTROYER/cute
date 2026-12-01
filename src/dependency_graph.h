#ifndef DEPENDENCY_TREE_H
#define DEPENDENCY_TREE_H

#include <semver.h>

#include "tools/list.h"

#include <stddef.h>

typedef struct dependency_graph_node {
	const char* package;
	list_t available_versions;

	list_t dependencies;

	bool resolved;
	semver_t version;
} dependency_graph_node_t;

typedef struct dependency {
	dependency_graph_node_t* node;
	cute_version_t requirement;
} dependency_t;

typedef struct dependency_graph {
	bool (*node_equal)(void*, void*);
	list_t dependencies;
} dependency_graph_t;

dependency_graph_t dependency_graph_new();
void dependency_graph_add_dep(dependency_graph_t* graph, const char* package, const char* deps[], size_t dep_count);

#endif
