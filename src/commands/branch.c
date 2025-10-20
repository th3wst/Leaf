#include <stdio.h>
#include <string.h>
#include <git2.h>
#include "branch.h"
#include "repo.h"
#include "colors.h"
#include "errors.h"

static int list_branches(git_repository *repo) {
    git_branch_iterator *iter = NULL;
    git_reference *ref = NULL;
    git_branch_t branch_type;
    const char *branch_name;
    git_reference *head = NULL;
    const char *head_name = NULL;
    int use_color = is_tty(STDOUT_FILENO);

    /* Get current branch */
    if (git_repository_head(&head, repo) == 0) {
        head_name = git_reference_shorthand(head);
    }

    /* Create branch iterator */
    if (git_branch_iterator_new(&iter, repo, GIT_BRANCH_LOCAL) != 0) {
        print_error("Failed to create branch iterator");
        if (head) git_reference_free(head);
        return 1;
    }

    /* Iterate through branches */
    while (git_branch_next(&ref, &branch_type, iter) == 0) {
        if (git_branch_name(&branch_name, ref) == 0) {
            int is_current = (head_name && strcmp(branch_name, head_name) == 0);

            if (use_color) {
                if (is_current) {
                    printf("%s* %s%s\n", COLOR_GREEN, branch_name, COLOR_RESET);
                } else {
                    printf("  %s\n", branch_name);
                }
            } else {
                printf("%s %s\n", is_current ? "*" : " ", branch_name);
            }
        }
        git_reference_free(ref);
    }

    git_branch_iterator_free(iter);
    if (head) git_reference_free(head);

    return 0;
}

static int create_branch(git_repository *repo, const char *branch_name) {
    git_reference *head_ref = NULL;
    git_commit *head_commit = NULL;
    git_reference *new_branch = NULL;
    git_oid head_oid;
    int error;

    /* Get HEAD commit */
    if (git_reference_name_to_id(&head_oid, repo, "HEAD") != 0) {
        print_error("Failed to resolve HEAD");
        return 1;
    }

    if (git_commit_lookup(&head_commit, repo, &head_oid) != 0) {
        print_error("Failed to lookup HEAD commit");
        return 1;
    }

    /* Create new branch */
    error = git_branch_create(&new_branch, repo, branch_name, head_commit, 0);

    if (error != 0) {
        const git_error *e = git_error_last();
        print_error("Failed to create branch");
        if (e) {
            fprintf(stderr, "Error: %s\n", e->message);
        }
        git_commit_free(head_commit);
        return 1;
    }

    printf("Created branch '%s'\n", branch_name);

    git_reference_free(new_branch);
    git_commit_free(head_commit);

    return 0;
}

static int delete_branch(git_repository *repo, const char *branch_name) {
    git_reference *branch = NULL;
    int error;

    /* Lookup branch */
    error = git_branch_lookup(&branch, repo, branch_name, GIT_BRANCH_LOCAL);

    if (error != 0) {
        const git_error *e = git_error_last();
        print_error("Failed to find branch");
        if (e) {
            fprintf(stderr, "Error: %s\n", e->message);
        }
        return 1;
    }

    /* Delete branch */
    error = git_branch_delete(branch);

    if (error != 0) {
        const git_error *e = git_error_last();
        print_error("Failed to delete branch");
        if (e) {
            fprintf(stderr, "Error: %s\n", e->message);
        }
        git_reference_free(branch);
        return 1;
    }

    printf("Deleted branch '%s'\n", branch_name);
    git_reference_free(branch);

    return 0;
}

int cmd_branch(const char *branch_name, int delete_flag) {
    git_repository *repo = NULL;
    int result;

    /* Open repository */
    repo = open_repository();
    if (!repo) {
        return 1;
    }

    /* List branches if no name provided */
    if (!branch_name) {
        result = list_branches(repo);
        git_repository_free(repo);
        return result;
    }

    /* Delete branch */
    if (delete_flag) {
        result = delete_branch(repo, branch_name);
        git_repository_free(repo);
        return result;
    }

    /* Create branch */
    result = create_branch(repo, branch_name);
    git_repository_free(repo);
    return result;
}
