#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <git2.h>
#include "leaf.h"
#include "colors.h"
#include "errors.h"
#include "clone.h"
#include "status.h"
#include "log.h"
#include "add.h"
#include "commit.h"
#include "init.h"
#include "branch.h"
#include "checkout.h"
#include "diff.h"

static void print_logo(void) {
    if (is_tty(STDOUT_FILENO)) {
        printf("%s%s%s", COLOR_GREEN, LEAF_LOGO, COLOR_RESET);
    } else {
        printf("%s", LEAF_LOGO);
    }
}

static void print_version(void) {
    print_logo();
    printf("Leaf v%s\n", LEAF_VERSION);
    printf("libgit2 v%d.%d.%d\n",
           LIBGIT2_VER_MAJOR, LIBGIT2_VER_MINOR, LIBGIT2_VER_REVISION);
}

static void print_help(void) {
    print_logo();
    printf("\nUsage: leaf <command> [options]\n\n");

    printf("Commands:\n");
    printf("  init [dir]           Create an empty Git repository\n");
    printf("  clone <url> [dir]    Clone a repository into a new directory\n");
    printf("  status               Show the working tree status\n");
    printf("  log [options]        Show commit logs\n");
    printf("  diff [file]          Show changes between commits, commit and working tree, etc\n");
    printf("  add <file>...        Add file contents to the index\n");
    printf("  commit -m <msg>      Record changes to the repository\n");
    printf("  branch [options]     List, create, or delete branches\n");
    printf("  checkout <branch>    Switch branches or restore working tree files\n");
    printf("\n");

    printf("Options:\n");
    printf("  --help, -h           Show this help message\n");
    printf("  --version, -v        Show version information\n");
    printf("\n");

    printf("Examples:\n");
    printf("  leaf init myrepo\n");
    printf("  leaf clone https://github.com/user/repo.git\n");
    printf("  leaf status\n");
    printf("  leaf log --max-count 10\n");
    printf("  leaf diff\n");
    printf("  leaf add file.txt\n");
    printf("  leaf commit -m \"Initial commit\"\n");
    printf("  leaf branch\n");
    printf("  leaf branch new-feature\n");
    printf("  leaf checkout new-feature\n");
    printf("\n");

    printf("Notes:\n");
    printf("  - Only public repositories are supported for clone\n");
    printf("  - Most commands require being run within a Git repository\n");
}

int main(int argc, char *argv[]) {
    int result = 0;

    /* Initialize libgit2 */
    git_libgit2_init();

    if (argc < 2) {
        print_help();
        git_libgit2_shutdown();
        return 1;
    }

    /* Version flag */
    if (strcmp(argv[1], "--version") == 0 || strcmp(argv[1], "-v") == 0) {
        print_version();
        git_libgit2_shutdown();
        return 0;
    }

    /* Help flag */
    if (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0) {
        print_help();
        git_libgit2_shutdown();
        return 0;
    }

    /* Init command */
    if (strcmp(argv[1], "init") == 0) {
        const char *path = (argc >= 3) ? argv[2] : ".";
        result = cmd_init(path);
        git_libgit2_shutdown();
        return result;
    }

    /* Clone command */
    if (strcmp(argv[1], "clone") == 0) {
        if (argc < 3) {
            print_error("clone command requires a repository URL");
            fprintf(stderr, "Usage: leaf clone <url> [directory]\n");
            git_libgit2_shutdown();
            return 1;
        }

        print_logo();
        printf("\n");

        const char *url = argv[2];
        const char *path = (argc >= 4) ? argv[3] : NULL;
        result = cmd_clone(url, path);
        git_libgit2_shutdown();
        return result;
    }

    /* Status command */
    if (strcmp(argv[1], "status") == 0) {
        result = cmd_status();
        git_libgit2_shutdown();
        return result;
    }

    /* Log command */
    if (strcmp(argv[1], "log") == 0) {
        int max_count = 20; /* Default */

        /* Parse --max-count option */
        for (int i = 2; i < argc; i++) {
            if (strcmp(argv[i], "--max-count") == 0 && i + 1 < argc) {
                max_count = atoi(argv[i + 1]);
                break;
            }
        }

        result = cmd_log(max_count);
        git_libgit2_shutdown();
        return result;
    }

    /* Diff command */
    if (strcmp(argv[1], "diff") == 0) {
        const char *path = (argc >= 3) ? argv[2] : NULL;
        result = cmd_diff(path);
        git_libgit2_shutdown();
        return result;
    }

    /* Add command */
    if (strcmp(argv[1], "add") == 0) {
        if (argc < 3) {
            print_error("add command requires at least one file");
            fprintf(stderr, "Usage: leaf add <file>...\n");
            git_libgit2_shutdown();
            return 1;
        }

        result = cmd_add(argc - 2, &argv[2]);
        git_libgit2_shutdown();
        return result;
    }

    /* Commit command */
    if (strcmp(argv[1], "commit") == 0) {
        const char *message = NULL;

        /* Parse -m option */
        for (int i = 2; i < argc; i++) {
            if (strcmp(argv[i], "-m") == 0 && i + 1 < argc) {
                message = argv[i + 1];
                break;
            }
        }

        if (!message) {
            print_error("commit command requires -m <message>");
            fprintf(stderr, "Usage: leaf commit -m \"commit message\"\n");
            git_libgit2_shutdown();
            return 1;
        }

        result = cmd_commit(message);
        git_libgit2_shutdown();
        return result;
    }

    /* Branch command */
    if (strcmp(argv[1], "branch") == 0) {
        const char *branch_name = (argc >= 3) ? argv[2] : NULL;
        int delete_branch = 0;

        /* Check for -d flag */
        if (argc >= 3 && strcmp(argv[2], "-d") == 0) {
            delete_branch = 1;
            branch_name = (argc >= 4) ? argv[3] : NULL;
        }

        result = cmd_branch(branch_name, delete_branch);
        git_libgit2_shutdown();
        return result;
    }

    /* Checkout command */
    if (strcmp(argv[1], "checkout") == 0) {
        if (argc < 3) {
            print_error("checkout command requires a branch name");
            fprintf(stderr, "Usage: leaf checkout <branch>\n");
            git_libgit2_shutdown();
            return 1;
        }

        result = cmd_checkout(argv[2]);
        git_libgit2_shutdown();
        return result;
    }

    /* Unknown command */
    print_error("Unknown command");
    fprintf(stderr, "Run 'leaf --help' for usage information\n");
    git_libgit2_shutdown();
    return 1;
}
