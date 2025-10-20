#include <stdio.h>
#include <git2.h>
#include "commit.h"
#include "repo.h"
#include "colors.h"
#include "errors.h"

int cmd_commit(const char *message) {
    git_repository *repo = NULL;
    git_index *index = NULL;
    git_oid tree_id, commit_id;
    git_tree *tree = NULL;
    git_signature *sig = NULL;
    git_reference *head = NULL;
    git_commit *parent_commit = NULL;
    const git_commit *parents[1];
    int parent_count = 0;
    int error = 0;

    /* Open repository */
    repo = open_repository();
    if (!repo) {
        return 1;
    }

    /* Get index */
    if (git_repository_index(&index, repo) != 0) {
        print_error("Failed to open index");
        git_repository_free(repo);
        return 1;
    }

    /* Create tree from index */
    if (git_index_write_tree(&tree_id, index) != 0) {
        print_error("Failed to write tree");
        git_index_free(index);
        git_repository_free(repo);
        return 1;
    }

    if (git_tree_lookup(&tree, repo, &tree_id) != 0) {
        print_error("Failed to lookup tree");
        git_index_free(index);
        git_repository_free(repo);
        return 1;
    }

    /* Create signature */
    if (git_signature_default(&sig, repo) != 0) {
        /* If no default config, use placeholder */
        if (git_signature_now(&sig, "Leaf User", "leaf@example.com") != 0) {
            print_error("Failed to create signature");
            print_warning("Please configure git user.name and user.email");
            git_tree_free(tree);
            git_index_free(index);
            git_repository_free(repo);
            return 1;
        }
    }

    /* Get parent commit if not initial commit */
    if (git_repository_head(&head, repo) == 0) {
        git_oid parent_oid;
        if (git_reference_name_to_id(&parent_oid, repo, "HEAD") == 0) {
            if (git_commit_lookup(&parent_commit, repo, &parent_oid) == 0) {
                parents[0] = parent_commit;
                parent_count = 1;
            }
        }
        git_reference_free(head);
    }

    /* Create commit */
    error = git_commit_create_v(
        &commit_id,
        repo,
        "HEAD",
        sig,
        sig,
        NULL,
        message,
        tree,
        parent_count,
        parent_count > 0 ? parents[0] : NULL
    );

    if (error != 0) {
        const git_error *e = git_error_last();
        print_error("Failed to create commit");
        if (e) {
            fprintf(stderr, "Error: %s\n", e->message);
        }
    } else {
        char oid_str[GIT_OID_HEXSZ + 1];
        git_oid_tostr(oid_str, sizeof(oid_str), &commit_id);

        if (is_tty(STDOUT_FILENO)) {
            printf("%s[%s]%s %s\n",
                   COLOR_GREEN, oid_str, COLOR_RESET, message);
        } else {
            printf("[%s] %s\n", oid_str, message);
        }
    }

    /* Cleanup */
    if (parent_commit) {
        git_commit_free(parent_commit);
    }
    git_signature_free(sig);
    git_tree_free(tree);
    git_index_free(index);
    git_repository_free(repo);

    return error;
}
