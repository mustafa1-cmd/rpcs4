# AGENTS.md

This file provides instructions and context for AI coding assistants working on the RPCS4 codebase. If you are an AI agent (e.g., GitHub Copilot, Claude, Cursor, or any automated tool), read this file carefully before making any changes.

## Project Overview

RPCS4 is an open-source PlayStation 4 emulator written in C++23 with a Qt6 desktop GUI. It consists of two main parts:

- **`core/`** — The emulation engine (static library `rpcs4_core`): PS4 hardware emulation, GCN GPU decompilation, Vulkan rendering, HLE OS libraries, ELF/SELF loading, and threading. This code must remain **Qt-free** (except `Emulator.hpp/.cpp` which bridges to Qt).
- **`src/`** — The Qt6 GUI application: main window, game list (table + grid), settings dialog (7 pages), log window, install dialogs, and configuration persistence via QSettings.

## Architecture Rules

### Strict Separation of Core and GUI

The `core/` library **must not** include any Qt headers. The sole bridge is `core/Emulator.hpp/.cpp`, which wraps `PS4::loadAndRun()` in a `std::thread` and emits Qt signals. Never add `#include <Q...>` to any other file under `core/`.

### PS4 Calling Convention

All PS4 system library functions exposed to guest code use the System V AMD64 ABI, marked with the `PS4_FUNC` macro (`__attribute__((sysv_abi))` on GCC/Clang). This is critical for correct parameter passing between emulated PS4 code and host code.

### Thread Safety

- The emulator runs guest code on a separate thread managed by `EmulatorController`.
- All GUI updates must go through Qt signals/slots (queued connections are automatic across threads).
- Never call `EmulatorController::bootGame()` or `EmulatorController::stopGame()` from a background thread — only from the main Qt thread.
- The Vulkan renderer (`VulkanRenderer`) is owned by the emulation thread and must not be accessed from the GUI thread.

## Coding Conventions

### C++

- **Standard:** C++23
- **Naming:**
  - Classes: `PascalCase` (`GameListModel`, `EmulatorController`, `VulkanRenderer`)
  - Functions/Methods: `camelCase` (`bootGame()`, `loadSettings()`)
  - Member variables: `m_` prefix (`m_games`, `m_searchBox`, `m_renderer`)
  - Constants: `kPascalCase` or `UPPER_SNAKE_CASE` (`kSidebarItemHeight`, `MAX_LOG_LINES`)
  - Namespaces: `PascalCase` (`PS4::GCN::Vulkan`)
  - Macros: `UPPER_SNAKE_CASE` (`PS4_FUNC`, `MAKE_LOG_FUNCTION`)
- **Braces:** Allman style (opening brace on its own line)
- **Indentation:** 4 spaces, no tabs
- **Includes:**
  - Project headers: `#include "gui/main_window.hpp"` (relative to `src/`)
  - Core headers: `#include <PlayStation4.hpp>` (angle brackets for core/)
  - System/Qt: `#include <QMainWindow>`
- **Memory:** Use smart pointers (`std::unique_ptr`, `std::shared_ptr`) where appropriate. Prefer stack allocation.
- **Qt Signals/Slots:** Use the new connect syntax: `connect(sender, &Sender::signal, receiver, &Receiver::slot)`

### Qt GUI Code

- Use Qt6 APIs exclusively (no Qt5 compat)
- All user-facing strings must use `tr()` for internationalization
- Set `objectName()` on all widgets for QSS targeting
- Provide `toolTip()` on interactive elements
- Keep the GUI responsive — do not block the main thread

### Core Emulation Code

- Follow the existing coding conventions in core/
- Mark PS4 callable functions with `PS4_FUNC`
- Use the `MAKE_LOG_FUNCTION` macro for logging
- Do not include Qt headers in core emulation files (except `Emulator.hpp/.cpp`)

## File Map

```
rpcs4/
├── CMakeLists.txt                  # Root CMake — builds `rpcs4` executable
├── core/
│   ├── CMakeLists.txt              # Builds `rpcs4_core` static library
│   ├── Emulator.hpp/.cpp           # Qt bridge (ONLY file in core that uses Qt)
│   ├── PlayStation4.hpp/.cpp       # Core init, loadAndRun(), main emulation loop
│   ├── Configuration.hpp           # Runtime config struct (not QSettings)
│   ├── Common/                     # Logger, helpers, types, error codes
│   ├── GCN/
│   │   ├── Shader/                 # GCN ISA decoder + decompiler to GLSL
│   │   ├── Backends/Vulkan/        # VulkanRenderer, pipelines, caches
│   │   └── Detiler/                # PS4 texture detiling (C code)
│   ├── Loaders/                    # ELF/SELF loader, SFO parser, Linker
│   ├── OS/                         # HLE kernel, threading, filesystem
│   │   └── Libraries/              # 30+ Sce* system libraries
│   └── PSN/                        # PSN provider interface (RPCN4)
├── src/
│   ├── main.cpp                    # QApplication + MainWindow creation
│   ├── gui/
│   │   ├── main_window.hpp/.cpp    # Menu bar, toolbar, status bar, game list host
│   │   ├── game_list/              # GameListModel, GameListWidget, GameGridView
│   │   ├── settings/               # SettingsDialog + 7 setting pages
│   │   └── dialogs/                # LogWindow, AboutDialog, PKG/Firmware install
│   └── util/
│       ├── config.hpp/.cpp         # EmuSettings (QSettings-based, 80+ settings)
│       └── game_info.hpp/.cpp      # GameInfo struct, SFO parser, directory scanner
├── resources/
│   ├── styles/dark_theme.qss       # 985-line dark theme stylesheet
│   ├── icons/                      # App icon and toolbar icons
│   └── resources.qrc               # Qt resource file
└── Dependencies/                   # Vendored submodules (CLI11, Dolphin/BitField, etc.)
```

## Common Pitfalls for AI Agents

1. **Adding Qt to core/**: This is the most common and most harmful mistake. The core library is a plain C++ library that must link without Qt. Only `core/Emulator.hpp/.cpp` may use Qt.

2. **Missing `PS4_FUNC`**: When adding new HLE library functions, always mark them with `PS4_FUNC`. Without it, parameters will be passed incorrectly on Linux/macOS (Windows x64 ABI differs from System V).

3. **Blocking the GUI thread**: File I/O, game scanning, and emulator booting must happen off the main thread. Use `QtConcurrent::run()` or `std::thread`.

4. **Thread-unsafe Vulkan access**: The Vulkan context is created and used on the emulation thread. Never call renderer methods from the GUI thread.

5. **Hardcoded paths**: Use `EmuSettings` to read user-configured paths. Never assume a fixed install directory.

6. **Platform-specific TLS**: `core/OS/Thread.cpp` has platform-specific TLS initialization (Windows `%gs:0x58`, Linux `%fs:0x0`, macOS `%gs:0x0`). If modifying threading code, ensure all three platforms are handled.

7. **QSS object names**: Every widget that is styled must have `setObjectName()` called. If you add a new widget and it doesn't pick up the dark theme, check that its objectName matches the QSS selectors.

8. **Game list model columns**: The `GameListModel` has exactly 8 columns (Icon, Title, Serial, Region, Firmware, Size, Compatibility, Status). Do not add or remove columns without updating both `data()`, `headerData()`, and the sort/filter proxy.

## Testing

There is no automated test suite yet. When making changes:
- Verify the project compiles on at least one platform
- Check that the GUI loads and the game list populates
- If modifying HLE libraries, test with a game that exercises that library
- If modifying the shader decompiler, test with multiple games that use different GPU features

## Commit Message Format

```
[category] Brief summary

Detailed explanation if needed.
```

Categories: `GUI`, `Core`, `GPU`, `Audio`, `Input`, `Build`, `CI`, `Docs`

## AI Disclosure Requirement

Per the project's AI Use policy (see README.md), any pull request that includes AI-generated code must disclose this in the PR description. Specify which parts were AI-generated and what human review was performed.
