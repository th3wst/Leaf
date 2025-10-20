#include <stdio.h>
#include <time.h>
#include <git2.h>
#include "log.h"
#include "repo.h"
#include "colors.h"
#include "errors.h"

static void format_time(char *buf, size_t buf_size, git_time_t time) {
    time_t t = (time_t)time;
    struct tm *tm_info = localtime(&t);
    strftime(buf, buf_size, "%a %b %d %H:%M:%S %Y", tm_info);
}

static void print_commit(const git_commit *commit) {
    const git_oid *oid = git_commit_id(commit);
    const git_signature *author = git_commit_author(commit);
    const char *message = git_commit_message(commit);
    char oid_str[GIT_OID_HEXSZ + 1];
    char time_buf[64];

    git_oid_tostr(oid_str, sizeof(oid_str), oid);
    format_time(time_buf, sizeof(time_buf), author->when.time);

    if (is_tty(STDOUT_FILENO)) {
        printf("%scommit %s%s\n", COLOR_YELLOW, oid_str, COLOR_RESET);
        printf("Author: %s <%s>\n", author->name, author->email);
        printf("Date:   %s\n\n", time_buf);
        printf("    %s\n", message);
    } else {
        printf("commit %s\n", oid_str);
        printf("Author: %s <%s>\n", author->name, author->email);
        printf("Date:   %s\n\n", time_buf);
        printf("    %s\n", message);
    }
}

int cmd_log(int max_count) {
    git_repository *repo = NULL;
    git_revwalk *walker = NULL;
    git_oid oid;
    git_commit *commit = NULL;
    int count = 0;
    int error;

    /* Open repository */
    repo = open_repository();
    if (!repo) {
        return 1;
    }

    /* Create revision walker */
    if (git_revwalk_new(&walker, repo) != 0) {
        print_error("Failed to create revision walker");
        git_repository_free(repo);
        return 1;
    }

    /* Start from HEAD */
    git_revwalk_sorting(walker, GIT_SORT_TIME);
    error = git_revwalk_push_head(walker);

    if (error != 0) {
        const git_error *e = git_error_last();
        print_error("Failed to read HEAD");
        if (e) {
            fprintf(stderr, "Error: %s\n", e->message);
        }
        git_revwalk_free(walker);
        git_repository_free(repo);
        return 1;
    }

    /* Walk commits */
    while (git_revwalk_next(&oid, walker) == 0 && count < max_count) {
        if (git_commit_lookup(&commit, repo, &oid) == 0) {
            print_commit(commit);
            git_commit_free(commit);
            count++;
        }
    }

    if (count == 0) {
        print_warning("No commits found");
    }

    git_revwalk_free(walker);
    git_repository_free(repo);

    return 0;
}
