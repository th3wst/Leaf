# Leaf 🍃

A lightweight Git client written in C, powered by libgit2.

## Features

- **clone** - Clone public repositories over HTTPS
- **status** - Show working tree status with colored output
- **log** - Display commit history
- **add** - Stage files for commit
- **commit** - Create new commits

## Installation

### Prerequisites

Install libgit2 development libraries:
```bash
# Ubuntu/Debian
sudo apt-get install libgit2-dev

# macOS (Homebrew)
brew install libgit2

# Fedora/RHEL
sudo dnf install libgit2-devel

# Arch Linux
sudo pacman -S libgit2
