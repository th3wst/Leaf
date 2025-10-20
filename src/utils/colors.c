#include <stdio.h>
#include <unistd.h>
#include "colors.h"

int is_tty(int fd) {
    return isatty(fd);
}

void print_colored(const char *color, const char *text) {
    if (is_tty(STDOUT_FILENO)) {
        printf("%s%s%s", color, text, COLOR_RESET);
    } else {
        printf("%s", text);
    }
}
