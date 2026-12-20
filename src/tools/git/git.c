#include <git2.h>

#include <git2/checkout.h>
#include <git2/clone.h>
#include <git2/remote.h>
#include <git2/types.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../tools.h"

#include "git.h"

static bool initialised = false;

static bool report_error(const char* operation, int error) {
    const git_error* git_err = git_error_last();

    fprintf(
        stderr,
        "Cute Git: %s failed: %s (error %d)\n",
        operation,
        git_err != NULL && git_err->message != NULL
            ? git_err->message
            : "Unknown libgit2 error",
        error
    );

    return false;
}

bool cute_git_init() {
    if (initialised)
        return true;

    int error = git_libgit2_init();
    if (error < 0)
        return report_error("initialisation", error);

    initialised = true;
    return true;
}

void cute_git_shutdown() {
    if (!initialised)
        return;

    git_libgit2_shutdown();
    initialised = false;
}

bool cute_git_repository_is_valid(const char* path) {
    if (path == NULL)
        return false;

    git_repository* repo = NULL;

    int error = git_repository_open(&repo, path);
    if (error < 0)
        return false;

    git_repository_free(repo);
    return true;
}

static bool checkout_tag(git_repository* repo, const char* version) {
    char* ref_name = format("refs/tags/%s", version);
    if (ref_name == NULL)
        return false;

    git_reference* tag = NULL;
    git_object* target = NULL;

    int error = git_reference_lookup(&tag, repo, ref_name);
    free(ref_name);

    if (error < 0)
        return report_error("tag lookup", error);

    error = git_reference_peel(&target, tag, GIT_OBJECT_COMMIT);

    git_reference_free(tag);

    if (error < 0)
        return report_error("tag resolution", error);

    git_checkout_options checkout_options = GIT_CHECKOUT_OPTIONS_INIT;

    checkout_options.checkout_strategy = GIT_CHECKOUT_SAFE;

    error = git_checkout_tree(repo, target, &checkout_options);

    if (error < 0) {
        git_object_free(target);
        return report_error("tag checkout", error);
    }

    error = git_repository_set_head_detached(repo, git_object_id(target));

    git_object_free(target);

    if (error < 0)
        return report_error("detaching HEAD", error);

    return true;
}

bool cute_git_clone(const char* url, const char* destination, const char* version) {
    if (!initialised || url == NULL || destination == NULL)
        return false;

    git_clone_options options = GIT_CLONE_OPTIONS_INIT;

    options.fetch_opts.depth = 1;
    options.fetch_opts.download_tags = GIT_REMOTE_DOWNLOAD_TAGS_ALL;
    options.checkout_opts.checkout_strategy = GIT_CHECKOUT_SAFE;

    git_repository* repo = NULL;

    int error = git_clone(&repo, url, destination, &options);

    if (error < 0)
        return report_error("clone", error);

    bool success = true;

    if (version != NULL)
        success = checkout_tag(repo, version);

    git_repository_free(repo);

    return success;
}
