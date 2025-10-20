#include <stdio.h>
#include <git2.h>
#include "status.h"
#include "repo.h"
#include "colors.h"
#include "errors.h"

static int print_status_entry(const char *path, unsigned int status_flags) {
    const char *status_text = NULL;
    const char *color = COLOR_RESET;

    if (status_flags & GIT_STATUS_INDEX_NEW) {
        status_text = "new file:   ";
        color = COLOR_GREEN;
    } else if (status_flags & GIT_STATUS_INDEX_MODIFIED) {
        status_text = "modified:   ";
        color = COLOR_GREEN;
    } else if (status_flags & GIT_STATUS_INDEX_DELETED) {
        status_text = "deleted:    ";
        color = COLOR_GREEN;
    } else if (status_flags & GIT_STATUS_INDEX_RENAMED) {
        status_text = "renamed:    ";
        color = COLOR_GREEN;
    } else if (status_flags & GIT_STATUS_WT_MODIFIED) {
        status_text = "modified:   ";
        color = COLOR_RED;
    } else if (status_flags & GIT_STATUS_WT_DELETED) {
        status_text = "deleted:    ";
        color = COLOR_RED;
    } else if (status_flags & GIT_STATUS_WT_NEW) {
        status_text = "untracked:  ";
        color = COLOR_RED;
    } else {
        return 0;
    }

    if (is_tty(STDOUT_FILENO)) {
        printf("\t%s%s%s%s\n", color, status_text, COLOR_RESET, path);
    } else {
        printf("\t%s%s\n", status_text, path);
    }

    return 0;
}

int cmd_status(void) {
    git_repository *repo = NULL;
    git_status_list *status_list = NULL;
    git_status_options opts = GIT_STATUS_OPTIONS_INIT;
    size_t i, count;
    int has_staged = 0, has_unstaged = 0, has_untracked = 0;

    /* Open repository */
    repo = open_repository();
    if (!repo) {
        return 1;
    }

    /* Get status list */
    opts.show = GIT_STATUS_SHOW_INDEX_AND_WORKDIR;
    opts.flags = GIT_STATUS_OPT_INCLUDE_UNTRACKED |
    GIT_STATUS_OPT_RENAMES_HEAD_TO_INDEX |
    GIT_STATUS_OPT_SORT_CASE_SENSITIVELY;

    if (git_status_list_new(&status_list, repo, &opts) != 0) {
        const git_error *e = git_error_last();
        print_error("Failed to get status");
        if (e) {
            fprintf(stderr, "Error: %s\n", e->message);
        }
        git_repository_free(repo);
        return 1;
    }

    count = git_status_list_entrycount(status_list);

    /* Check what types of changes we have */
    for (i = 0; i < count; i++) {
        const git_status_entry *entry = git_status_byindex(status_list, i);
        unsigned int status = entry->status;

        if (status & (GIT_STATUS_INDEX_NEW | GIT_STATUS_INDEX_MODIFIED |
            GIT_STATUS_INDEX_DELETED | GIT_STATUS_INDEX_RENAMED)) {
            has_staged = 1;
            }
            if (status & (GIT_STATUS_WT_MODIFIED | GIT_STATUS_WT_DELETED)) {
                has_unstaged = 1;
            }
            if (status & GIT_STATUS_WT_NEW) {
                has_untracked = 1;
            }
    }

    /* Print branch information */
    git_reference *head = NULL;
    if (git_repository_head(&head, repo) == 0) {
        const char *branch_name = git_reference_shorthand(head);
        if (is_tty(STDOUT_FILENO)) {
            printf("On branch %s%s%s\n", COLOR_CYAN, branch_name, COLOR_RESET);
        } else {
            printf("On branch %s\n", branch_name);
        }
        git_reference_free(head);
    } else {
        printf("Not currently on any branch\n");
    }

    /* Print status sections */
    if (has_staged) {
        printf("\nChanges to be committed:\n");
        if (is_tty(STDOUT_FILENO)) {
            printf("  %s(use \"git reset HEAD <file>...\" to unstage)%s\n\n",
                   COLOR_GRAY, COLOR_RESET);
        }

        for (i = 0; i < count; i++) {
            const git_status_entry *entry = git_status_byindex(status_list, i);
            if (entry->status & (GIT_STATUS_INDEX_NEW | GIT_STATUS_INDEX_MODIFIED |
                GIT_STATUS_INDEX_DELETED | GIT_STATUS_INDEX_RENAMED)) {
                print_status_entry(entry->head_to_index->new_file.path, entry->status);
                }
        }
    }

    if (has_unstaged) {
        printf("\nChanges not staged for commit:\n");
        if (is_tty(STDOUT_FILENO)) {
            printf("  %s(use \"leaf add <file>...\" to update what will be committed)%s\n\n",
                   COLOR_GRAY, COLOR_RESET);
        }

        for (i = 0; i < count; i++) {
            const git_status_entry *entry = git_status_byindex(status_list, i);
            if (entry->status & (GIT_STATUS_WT_MODIFIED | GIT_STATUS_WT_DELETED)) {
                const char *path = entry->index_to_workdir ?
                entry->index_to_workdir->new_file.path : "";
                print_status_entry(path, entry->status);
            }
        }
    }

    if (has_untracked) {
        printf("\nUntracked files:\n");
        if (is_tty(STDOUT_FILENO)) {
            printf("  %s(use \"leaf add <file>...\" to include in what will be committed)%s\n\n",
                   COLOR_GRAY, COLOR_RESET);
        }

        for (i = 0; i < count; i++) {
            const git_status_entry *entry = git_status_byindex(status_list, i);
            if (entry->status & GIT_STATUS_WT_NEW) {
                const char *path = entry->index_to_workdir ?
                entry->index_to_workdir->new_file.path : "";
                print_status_entry(path, entry->status);
            }
        }
    }

    if (!has_staged && !has_unstaged && !has_untracked) {
        printf("\nnothing to commit, working tree clean\n");
    }

    git_status_list_free(status_list);
    git_repository_free(repo);

    return 0;
}
