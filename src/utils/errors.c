#include <stdio.h>
#include <unistd.h>
#include "errors.h"
#include "colors.h"

void print_error(const char *message) {
    int use_color = is_tty(STDERR_FILENO);
    if (use_color) {
        fprintf(stderr, "%sError:%s %s\n", COLOR_RED, COLOR_RESET, message);
    } else {
        fprintf(stderr, "Error: %s\n", message);
    }
}

void print_warning(const char *message) {
    int use_color = is_tty(STDOUT_FILENO);
    if (use_color) {
        printf("%sWarning:%s %s\n", COLOR_YELLOW, COLOR_RESET, message);
    } else {
        printf("Warning: %s\n", message);
    }
}

void print_info(const char *message) {
    int use_color = is_tty(STDOUT_FILENO);
    if (use_color) {
        printf("%sInfo:%s %s\n", COLOR_BLUE, COLOR_RESET, message);
    } else {
        printf("Info: %s\n", message);
    }
}

void print_success(const char *message) {
    int use_color = is_tty(STDOUT_FILENO);
    if (use_color) {
        printf("%s✓%s %s\n", COLOR_GREEN, COLOR_RESET, message);
    } else {
        printf("✓ %s\n", message);
    }
}
