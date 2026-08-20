# Contributing to RPCS4

Thank you for your interest in contributing to RPCS4! This document provides guidelines for contributing to the project.

## Getting Started

1. Fork the repository on GitHub
2. Clone your fork locally with `--recursive` to fetch submodules
3. Create a branch: `git checkout -b feature/your-feature-name`
4. Build the project following [BUILDING.md](BUILDING.md)
5. Make your changes
6. Test your changes
7. Open a Pull Request against the `master` branch

## Coding Style

RPCS4 follows these conventions:

### C++

- **Standard:** C++23
- **Naming:**
  - Classes: `PascalCase` (e.g., `GameListModel`, `EmulatorController`)
  - Functions/Methods: `camelCase` (e.g., `bootGame()`, `loadSettings()`)
  - Member variables: `m_` prefix (e.g., `m_games`, `m_searchBox`)
  - Constants: `kPascalCase` or `UPPER_SNAKE_CASE` (e.g., `kSidebarItemHeight`, `MAX_LOG_LINES`)
  - Namespaces: `PascalCase` (e.g., `PS4::GCN::Vulkan`)
  - Macros: `UPPER_SNAKE_CASE` (e.g., `PS4_FUNC`, `Q_OBJECT`)
  - Free functions: `camelCase` or `snake_case` (consistency within a file)
- **Braces:** Allman style (opening brace on its own line)
- **Indentation:** 4 spaces, no tabs
- **Includes:**
  - Project headers: `#include "gui/main_window.hpp"` (relative to `src/`)
  - Core headers: `#include <PlayStation4.hpp>` (angle brackets for core/)
  - System/Qt: `#include <QMainWindow>`
- **Memory:** Use smart pointers (`std::unique_ptr`, `std::shared_ptr`) where appropriate. Prefer stack allocation.
- **Qt Signals/Slots:** Use the new connect syntax: `connect(sender, &Sender::signal, receiver, &Receiver::slot)`
- **Error Handling:** Use `Q_ASSERT` for debug checks, return error codes or throw `std::runtime_error` for failures

### Qt GUI Code

- Use Qt6 APIs exclusively (no Qt5 compat)
- All user-facing strings must use `tr()` for internationalization
- Set `objectName()` on all widgets for QSS targeting
- Provide `toolTip()` on interactive elements
- Keep the GUI responsive — do not block the main thread

### Core Emulation Code

- Follow the existing ChonkyStation4 coding conventions
- Mark PS4 callable functions with `PS4_FUNC` (`__attribute__((sysv_abi))`)
- Use the `MAKE_LOG_FUNCTION` macro for logging
- Do not include Qt headers in core emulation files (except `Emulator.hpp/.cpp`)

## Commit Messages

Write clear, descriptive commit messages:

```
[category] Brief summary of the change

Detailed explanation of what was changed and why, if necessary.
```

Categories: `GUI`, `Core`, `GPU`, `Audio`, `Input`, `Build`, `CI`, `Docs`

Examples:
```
[GUI] Add grid view mode for game library

[Core] Fix TLS initialization on Linux x86-64

[GPU] Implement resolve-to-depth texture format
```

## Pull Request Process

1. Ensure your code builds cleanly on all target platforms (or note platform-specific changes)
2. Update documentation if you add new features or change build requirements
3. Add tests for new functionality where applicable
4. Keep PRs focused on a single concern — split large changes into multiple PRs
5. Respond to code review feedback promptly

## Reporting Bugs

When reporting bugs, please include:

- **RPCS4 version** or commit hash
- **Operating system** and version
- **CPU and GPU** models
- **Game title**, version, and serial (CUSAxxxxx)
- **Steps to reproduce** the issue
- **Log output** (from Utilities → Log Window)
- **Screenshots** if applicable

## Feature Requests

Open an issue with the `[Feature Request]` prefix. Describe:

- The feature you want
- Why it would be useful
- Any relevant examples from other emulators (RPCS3, Citra, Dolphin, etc.)

## AI-Generated Code

See the [AI Use](README.md#ai-use) section in the README.

**Pull requests opened by AI agents or automated tools must include a disclosure in the PR description** stating the scope of AI involvement — which parts were AI-generated and what human testing or review was performed prior to submission.