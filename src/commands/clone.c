#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <git2.h>
#include <unistd.h>
#include "clone.h"
#include "colors.h"
#include "errors.h"
#include "repo.h"

typedef struct {
    int use_color;
    int transfer_complete;
    int checkout_complete;
    size_t total_objects;
    size_t total_files;
} clone_progress_data;

static int fetch_progress_cb(const git_indexer_progress *stats, void *payload) {
    clone_progress_data *pd = (clone_progress_data *)payload;

    pd->total_objects = stats->total_objects;

    if (stats->received_objects == stats->total_objects && stats->total_objects > 0) {
        if (!pd->transfer_complete) {
            printf("\r");
            if (pd->use_color) {
                printf("%s✓%s Received %u/%u objects (100%%)%s\n",
                       COLOR_GREEN, COLOR_RESET,
                       stats->received_objects, stats->total_objects,
                       "\033[K");
            } else {
                printf("✓ Received %u/%u objects (100%%)\n",
                       stats->received_objects, stats->total_objects);
            }
            fflush(stdout);
            pd->transfer_complete = 1;
        }
    } else if (stats->total_objects > 0) {
        int percentage = (stats->received_objects * 100) / stats->total_objects;
        printf("\r  Receiving objects: %d%% (%u/%u)%s",
               percentage,
               stats->received_objects,
               stats->total_objects,
               pd->use_color ? "\033[K" : "");
        fflush(stdout);
    }

    return 0;
}

static void checkout_progress_cb(const char *path, size_t completed_steps,
                                 size_t total_steps, void *payload) {
    clone_progress_data *pd = (clone_progress_data *)payload;

    (void)path;

    pd->total_files = total_steps;

    if (total_steps > 0) {
        if (completed_steps == total_steps && !pd->checkout_complete) {
            printf("\r");
            if (pd->use_color) {
                printf("%s✓%s Checked out %zu files (100%%)%s\n",
                       COLOR_GREEN, COLOR_RESET, total_steps, "\033[K");
            } else {
                printf("✓ Checked out %zu files (100%%)\n", total_steps);
            }
            fflush(stdout);
            pd->checkout_complete = 1;
        } else if (!pd->checkout_complete && completed_steps % 100 == 0) {
            /* Only update every 100 files to reduce spam on large repos */
            int percentage = (completed_steps * 100) / total_steps;
            printf("\r  Checking out files: %d%% (%zu/%zu)%s",
                   percentage,
                   completed_steps,
                   total_steps,
                   pd->use_color ? "\033[K" : "");
            fflush(stdout);
        }
    }
                                 }

                                 static int verify_clone(const char *path) {
                                     struct stat st;
                                     char git_dir[512];
                                     char head_file[512];

                                     /* Check if directory exists */
                                     if (stat(path, &st) != 0 || !S_ISDIR(st.st_mode)) {
                                         return 0;
                                     }

                                     /* Check if .git directory exists */
                                     snprintf(git_dir, sizeof(git_dir), "%s/.git", path);
                                     if (stat(git_dir, &st) != 0 || !S_ISDIR(st.st_mode)) {
                                         return 0;
                                     }

                                     /* Check if HEAD file exists */
                                     snprintf(head_file, sizeof(head_file), "%s/.git/HEAD", path);
                                     if (stat(head_file, &st) != 0 || !S_ISREG(st.st_mode)) {
                                         return 0;
                                     }

                                     return 1;
                                 }

                                 int cmd_clone(const char *url, const char *path) {
                                     git_repository *repo = NULL;
                                     git_clone_options clone_opts = GIT_CLONE_OPTIONS_INIT;
                                     clone_progress_data progress_data = {0};
                                     char *repo_name = NULL;
                                     int error = 0;

                                     progress_data.use_color = is_tty(STDOUT_FILENO);
                                     progress_data.transfer_complete = 0;
                                     progress_data.checkout_complete = 0;

                                     /* Determine target directory */
                                     if (path) {
                                         repo_name = strdup(path);
                                     } else {
                                         repo_name = extract_repo_name(url);
                                     }

                                     printf("Cloning into '%s'...\n", repo_name);

                                     /* Configure clone options */
                                     clone_opts.checkout_opts.checkout_strategy = GIT_CHECKOUT_SAFE;
                                     clone_opts.checkout_opts.progress_cb = checkout_progress_cb;
                                     clone_opts.checkout_opts.progress_payload = &progress_data;

                                     clone_opts.fetch_opts.callbacks.transfer_progress = fetch_progress_cb;
                                     clone_opts.fetch_opts.callbacks.payload = &progress_data;

                                     /* Perform clone */
                                     error = git_clone(&repo, url, repo_name, &clone_opts);

                                     if (error != 0) {
                                         const git_error *e = git_error_last();
                                         print_error("Failed to clone repository");
                                         if (e) {
                                             fprintf(stderr, "Error: %s\n", e->message);
                                         }
                                         free(repo_name);
                                         return 1;
                                     }

                                     /* Clear any remaining progress line */
                                     printf("\r%s", progress_data.use_color ? "\033[K" : "                                        \n");

                                     /* Verify the clone was successful */
                                     if (!verify_clone(repo_name)) {
                                         print_warning("Clone may be incomplete - repository structure not found");
                                     } else {
                                         if (progress_data.use_color) {
                                             printf("%s✓%s Clone completed successfully\n", COLOR_GREEN, COLOR_RESET);
                                         } else {
                                             printf("✓ Clone completed successfully\n");
                                         }
                                         printf("  Objects: %zu\n", progress_data.total_objects);
                                         printf("  Files: %zu\n", progress_data.total_files);
                                     }

                                     printf("\nRepository cloned to: %s/\n", repo_name);

                                     git_repository_free(repo);
                                     free(repo_name);

                                     return 0;
                                 }
