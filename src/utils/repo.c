#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <git2.h>
#include "repo.h"
#include "errors.h"

git_repository *open_repository(void) {
    git_repository *repo = NULL;
    int error = git_repository_open_ext(&repo, ".", 0, NULL);

    if (error != 0) {
        const git_error *e = git_error_last();
        print_error("Not a git repository (or any parent up to mount point)");
        if (e) {
            fprintf(stderr, "Details: %s\n", e->message);
        }
        return NULL;
    }

    return repo;
}

char *extract_repo_name(const char *url) {
    const char *last_slash = strrchr(url, '/');
    if (!last_slash) {
        return strdup("repo");
    }

    const char *repo_start = last_slash + 1;
    char *repo_name = strdup(repo_start);

    /* Remove .git suffix if present */
    char *dot_git = strstr(repo_name, ".git");
    if (dot_git && dot_git == repo_name + strlen(repo_name) - 4) {
        *dot_git = '\0';
    }

    return repo_name;
}
