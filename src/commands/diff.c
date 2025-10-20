#include <stdio.h>
#include <git2.h>
#include "diff.h"
#include "repo.h"
#include "colors.h"
#include "errors.h"

static int diff_line_cb(const git_diff_delta *delta, const git_diff_hunk *hunk,
                        const git_diff_line *line, void *payload) {
    int use_color = *(int *)payload;

    (void)delta;
    (void)hunk;

    if (use_color) {
        switch (line->origin) {
            case GIT_DIFF_LINE_CONTEXT:
                printf(" %.*s", (int)line->content_len, line->content);
                break;
            case GIT_DIFF_LINE_ADDITION:
                printf("%s+%s%.*s%s", COLOR_GREEN, COLOR_RESET,
                       (int)line->content_len, line->content, COLOR_RESET);
                break;
            case GIT_DIFF_LINE_DELETION:
                printf("%s-%s%.*s%s", COLOR_RED, COLOR_RESET,
                       (int)line->content_len, line->content, COLOR_RESET);
                break;
            case GIT_DIFF_LINE_FILE_HDR:
                printf("%s%.*s%s", COLOR_BOLD_YELLOW,
                       (int)line->content_len, line->content, COLOR_RESET);
                break;
            case GIT_DIFF_LINE_HUNK_HDR:
                printf("%s%.*s%s", COLOR_CYAN,
                       (int)line->content_len, line->content, COLOR_RESET);
                break;
            default:
                printf("%.*s", (int)line->content_len, line->content);
                break;
        }
    } else {
        printf("%c%.*s", line->origin,
               (int)line->content_len, line->content);
    }

    return 0;
                        }

                        int cmd_diff(const char *path) {
                            git_repository *repo = NULL;
                            git_diff *diff = NULL;
                            git_diff_options diff_opts = GIT_DIFF_OPTIONS_INIT;
                            int use_color = is_tty(STDOUT_FILENO);
                            int error;

                            /* Open repository */
                            repo = open_repository();
                            if (!repo) {
                                return 1;
                            }

                            /* Configure diff options */
                            diff_opts.flags = GIT_DIFF_NORMAL;

                            if (path) {
                                /* Diff specific file */
                                diff_opts.pathspec.strings = (char **)&path;
                                diff_opts.pathspec.count = 1;
                            }

                            /* Create diff between HEAD and working directory */
                            error = git_diff_index_to_workdir(&diff, repo, NULL, &diff_opts);

                            if (error != 0) {
                                const git_error *e = git_error_last();
                                print_error("Failed to create diff");
                                if (e) {
                                    fprintf(stderr, "Error: %s\n", e->message);
                                }
                                git_repository_free(repo);
                                return 1;
                            }

                            /* Print diff */
                            error = git_diff_print(diff, GIT_DIFF_FORMAT_PATCH, diff_line_cb, &use_color);

                            if (error != 0) {
                                const git_error *e = git_error_last();
                                print_error("Failed to print diff");
                                if (e) {
                                    fprintf(stderr, "Error: %s\n", e->message);
                                }
                                git_diff_free(diff);
                                git_repository_free(repo);
                                return 1;
                            }

                            git_diff_free(diff);
                            git_repository_free(repo);

                            return 0;
                        }
