#include <stdio.h>
#include <string.h>
#include <git2.h>
#include "checkout.h"
#include "repo.h"
#include "colors.h"
#include "errors.h"

int cmd_checkout(const char *branch_name) {
    git_repository *repo = NULL;
    git_reference *branch_ref = NULL;
    git_object *treeish = NULL;
    git_checkout_options checkout_opts = GIT_CHECKOUT_OPTIONS_INIT;
    char refname[256];
    int error;

    /* Open repository */
    repo = open_repository();
    if (!repo) {
        return 1;
    }

    /* Build reference name */
    snprintf(refname, sizeof(refname), "refs/heads/%s", branch_name);

    /* Lookup branch */
    error = git_reference_lookup(&branch_ref, repo, refname);

    if (error != 0) {
        const git_error *e = git_error_last();
        print_error("Failed to find branch");
        fprintf(stderr, "Branch: %s\n", branch_name);
        if (e) {
            fprintf(stderr, "Error: %s\n", e->message);
        }
        git_repository_free(repo);
        return 1;
    }

    /* Get the tree object */
    error = git_reference_peel(&treeish, branch_ref, GIT_OBJECT_TREE);

    if (error != 0) {
        const git_error *e = git_error_last();
        print_error("Failed to peel reference to tree");
        if (e) {
            fprintf(stderr, "Error: %s\n", e->message);
        }
        git_reference_free(branch_ref);
        git_repository_free(repo);
        return 1;
    }

    /* Checkout the tree */
    checkout_opts.checkout_strategy = GIT_CHECKOUT_SAFE;
    error = git_checkout_tree(repo, treeish, &checkout_opts);

    if (error != 0) {
        const git_error *e = git_error_last();
        print_error("Failed to checkout tree");
        if (e) {
            fprintf(stderr, "Error: %s\n", e->message);
        }
        git_object_free(treeish);
        git_reference_free(branch_ref);
        git_repository_free(repo);
        return 1;
    }

    /* Set HEAD to point to the new branch */
    error = git_repository_set_head(repo, refname);

    if (error != 0) {
        const git_error *e = git_error_last();
        print_error("Failed to set HEAD");
        if (e) {
            fprintf(stderr, "Error: %s\n", e->message);
        }
        git_object_free(treeish);
        git_reference_free(branch_ref);
        git_repository_free(repo);
        return 1;
    }

    if (is_tty(STDOUT_FILENO)) {
        printf("Switched to branch '%s%s%s'\n",
               COLOR_CYAN, branch_name, COLOR_RESET);
    } else {
        printf("Switched to branch '%s'\n", branch_name);
    }

    git_object_free(treeish);
    git_reference_free(branch_ref);
    git_repository_free(repo);

    return 0;
}
