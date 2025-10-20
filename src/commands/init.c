#include <stdio.h>
#include <git2.h>
#include "init.h"
#include "colors.h"
#include "errors.h"

int cmd_init(const char *path) {
    git_repository *repo = NULL;
    int error;

    /* Initialize repository */
    error = git_repository_init(&repo, path, 0);

    if (error != 0) {
        const git_error *e = git_error_last();
        print_error("Failed to initialize repository");
        if (e) {
            fprintf(stderr, "Error: %s\n", e->message);
        }
        return 1;
    }

    if (is_tty(STDOUT_FILENO)) {
        printf("Initialized empty Git repository in %s%s/.git/%s\n",
               COLOR_CYAN, path, COLOR_RESET);
    } else {
        printf("Initialized empty Git repository in %s/.git/\n", path);
    }

    git_repository_free(repo);
    return 0;
}
