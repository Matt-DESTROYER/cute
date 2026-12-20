#ifndef CUTE_GIT_H
#define CUTE_GIT_H

#include <stdbool.h>

bool cute_git_init();
void cute_git_shutdown();

bool cute_git_repository_is_valid(const char* path);
bool cute_git_clone(const char* url, const char* destination, const char* version);

bool git_repository_is_valid(const char* path);

#endif
