#ifndef TOOLS_H
#define TOOLS_H

/*
TODO:
This file shouldn't really exist. The tools/ directory should become
utils/ and these functions should be moved to better places.
*/

#if defined(_WIN32) || defined(_WIN64)
	#define __WINDOWS 1
#else
	#define __WINDOWS 0
#endif

#include <stdbool.h>
#include <stddef.h>

extern const char* AUTO_GENERATED_HEADER;

size_t slice_until(const char* string, char until);
char* bounded_strdup(const char* string, size_t start, size_t end);

char* format(const char* template_string, ...);

void flatten_directory_name(char* buffer);

bool fetch_package(char* repo_url, char* package_name, char* location, char* version);

int int_min(int x, int y);

#endif

