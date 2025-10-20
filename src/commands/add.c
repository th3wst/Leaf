#include <stdio.h>
#include <git2.h>
#include "add.h"
#include "repo.h"
#include "errors.h"

int cmd_add(int argc, char **argv) {
    git_repository *repo = NULL;
    git_index *index = NULL;
    int i;
    int error = 0;

    /* Open repository */
    repo = open_repository();
    if (!repo) {
        return 1;
    }

    /* Get repository index */
    if (git_repository_index(&index, repo) != 0) {
        const git_error *e = git_error_last();
        print_error("Failed to open repository index");
        if (e) {
            fprintf(stderr, "Error: %s\n", e->message);
        }
        git_repository_free(repo);
        return 1;
    }

    /* Add each file to index */
    for (i = 0; i < argc; i++) {
        const char *path = argv[i];

        if (git_index_add_bypath(index, path) != 0) {
            const git_error *e = git_error_last();
            print_error("Failed to add file to index");
            fprintf(stderr, "File: %s\n", path);
            if (e) {
                fprintf(stderr, "Error: %s\n", e->message);
            }
            error = 1;
        } else {
            printf("Added '%s'\n", path);
        }
    }

    /* Write index to disk */
    if (error == 0 && git_index_write(index) != 0) {
        const git_error *e = git_error_last();
        print_error("Failed to write index");
        if (e) {
            fprintf(stderr, "Error: %s\n", e->message);
        }
        error = 1;
    }

    git_index_free(index);
    git_repository_free(repo);

    return error;
}
