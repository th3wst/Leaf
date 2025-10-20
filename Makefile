# Leaf Git Client Makefile
# Supports: Linux, macOS, BSD

# Compiler and flags
CC := gcc
CFLAGS := -Wall -Wextra -Wpedantic -std=c11 -O2
CFLAGS += $(shell pkg-config --cflags libgit2 2>/dev/null || echo "-I/usr/include -I/usr/local/include")
LDFLAGS := $(shell pkg-config --libs libgit2 2>/dev/null || echo "-lgit2")

# Directories
SRC_DIR := src
BUILD_DIR := build
BIN_DIR := .
COMMANDS_DIR := $(SRC_DIR)/commands
UTILS_DIR := $(SRC_DIR)/utils

# Target binary
TARGET := $(BIN_DIR)/leaf

# Source files
MAIN_SRC := $(SRC_DIR)/main.c
COMMAND_SRCS := $(wildcard $(COMMANDS_DIR)/*.c)
UTILS_SRCS := $(wildcard $(UTILS_DIR)/*.c)
ALL_SRCS := $(MAIN_SRC) $(COMMAND_SRCS) $(UTILS_SRCS)

# Object files
MAIN_OBJ := $(BUILD_DIR)/main.o
COMMAND_OBJS := $(patsubst $(COMMANDS_DIR)/%.c,$(BUILD_DIR)/commands_%.o,$(COMMAND_SRCS))
UTILS_OBJS := $(patsubst $(UTILS_DIR)/%.c,$(BUILD_DIR)/utils_%.o,$(UTILS_SRCS))
ALL_OBJS := $(MAIN_OBJ) $(COMMAND_OBJS) $(UTILS_OBJS)

# Include directories
INCLUDES := -I$(SRC_DIR) -I$(COMMANDS_DIR) -I$(UTILS_DIR)

# Debug build support
DEBUG ?= 0
ifeq ($(DEBUG), 1)
    CFLAGS += -g -O0 -DDEBUG
else
    CFLAGS += -DNDEBUG
endif

# Platform detection
UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Darwin)
    # macOS specific flags
    CFLAGS += -D_DARWIN_C_SOURCE
endif
ifeq ($(UNAME_S),Linux)
    # Linux specific flags
    CFLAGS += -D_POSIX_C_SOURCE=200809L
endif

# Color output
NO_COLOR := \033[0m
GREEN := \033[32m
YELLOW := \033[33m
BLUE := \033[34m

# Default target
.PHONY: all
all: $(TARGET)

# Create build directory
$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)

# Link target
$(TARGET): $(ALL_OBJS)
	@printf "$(GREEN)Linking$(NO_COLOR) $@\n"
	@$(CC) $(ALL_OBJS) $(LDFLAGS) -o $@
	@printf "$(GREEN)Build complete!$(NO_COLOR) Run with: ./leaf --help\n"

# Compile main
$(MAIN_OBJ): $(MAIN_SRC) | $(BUILD_DIR)
	@printf "$(BLUE)Compiling$(NO_COLOR) $<\n"
	@$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

# Compile command sources
$(BUILD_DIR)/commands_%.o: $(COMMANDS_DIR)/%.c | $(BUILD_DIR)
	@printf "$(BLUE)Compiling$(NO_COLOR) $<\n"
	@$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

# Compile utility sources
$(BUILD_DIR)/utils_%.o: $(UTILS_DIR)/%.c | $(BUILD_DIR)
	@printf "$(BLUE)Compiling$(NO_COLOR) $<\n"
	@$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

# Clean build artifacts
.PHONY: clean
clean:
	@printf "$(YELLOW)Cleaning$(NO_COLOR) build artifacts\n"
	@rm -rf $(BUILD_DIR) $(TARGET)

# Install to system (requires sudo)
.PHONY: install
install: $(TARGET)
	@printf "$(GREEN)Installing$(NO_COLOR) leaf to /usr/local/bin\n"
	@install -m 755 $(TARGET) /usr/local/bin/leaf
	@printf "$(GREEN)Installation complete!$(NO_COLOR)\n"

# Uninstall from system
.PHONY: uninstall
uninstall:
	@printf "$(YELLOW)Uninstalling$(NO_COLOR) leaf from /usr/local/bin\n"
	@rm -f /usr/local/bin/leaf

# Debug build
.PHONY: debug
debug:
	@$(MAKE) DEBUG=1

# Run tests (basic sanity checks)
.PHONY: test
test: $(TARGET)
	@printf "$(BLUE)Running tests$(NO_COLOR)\n"
	@./$(TARGET) --version
	@./$(TARGET) --help
	@printf "$(GREEN)Tests passed!$(NO_COLOR)\n"

# Check dependencies
.PHONY: check-deps
check-deps:
	@printf "$(BLUE)Checking dependencies$(NO_COLOR)\n"
	@command -v $(CC) >/dev/null 2>&1 || { printf "$(YELLOW)Warning:$(NO_COLOR) $(CC) not found\n"; exit 1; }
	@pkg-config --exists libgit2 || { printf "$(YELLOW)Warning:$(NO_COLOR) libgit2 not found. Install with:\n  Ubuntu/Debian: sudo apt-get install libgit2-dev\n  macOS: brew install libgit2\n  Fedora: sudo dnf install libgit2-devel\n"; exit 1; }
	@printf "$(GREEN)All dependencies satisfied$(NO_COLOR)\n"

# Show help
.PHONY: help
help:
	@echo "Leaf Git Client - Makefile targets:"
	@echo ""
	@echo "  make              Build the project (default)"
	@echo "  make debug        Build with debug symbols"
	@echo "  make clean        Remove build artifacts"
	@echo "  make install      Install to /usr/local/bin (requires sudo)"
	@echo "  make uninstall    Remove from /usr/local/bin"
	@echo "  make test         Run basic sanity tests"
	@echo "  make check-deps   Verify all dependencies are installed"
	@echo "  make help         Show this help message"
	@echo ""
	@echo "Variables:"
	@echo "  DEBUG=1           Enable debug build"
	@echo ""

.PHONY: rebuild
rebuild: clean all
