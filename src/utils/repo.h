#ifndef REPO_H
#define REPO_H

#include <git2.h>

/* Open repository in current directory or parent directories */
git_repository *open_repository(void);

/* Extract repository name from URL */
char *extract_repo_name(const char *url);

#endif /* REPO_H */
