# Building RPCS4

## Table of Contents

- [Prerequisites](#prerequisites)
  - [All Platforms](#all-platforms)
  - [Windows](#windows)
  - [Linux](#linux)
  - [macOS](#macos)
- [Getting the Source](#getting-the-source)
- [Building](#building)
  - [CMake Configuration](#cmake-configuration)
  - [Compiling](#compiling)
- [Build Options](#build-options)
- [Troubleshooting](#troubleshooting)

## Prerequisites

### All Platforms

| Dependency | Minimum Version | Required | Notes |
|------------|----------------|----------|-------|
| CMake | 3.22 | Yes | |
| C++ Compiler | C++23 support | Yes | MSVC 2022 17.5+, GCC 13+, Clang 16+ |
| Qt6 | 6.5 | Yes | Core, Widgets, Gui, Network, and LinguistTools (Qt Tools) modules |
| Vulkan SDK | 1.2 | Yes | Headers and loader |
| SDL2 | 2.0.14+ | Required | Audio, controller input, and DualSense HIDAPI |
| Git | 2.0 | Yes | For submodules |

### Windows

- **Compiler:** Visual Studio 2022 (MSVC) 17.5 or later with C++23 support
- **Windows SDK:** 10.0.19041.0 or later
- **Vulkan SDK:** Install from [LunarG](https://vulkan.lunarg.com/sdk/home) (includes glslang, SPIRV-Tools)
- **Qt6:** Install via the [Qt Online Installer](https://www.qt.io/download-qt-installer), including the Qt Tools / LinguistTools component, or vcpkg with the matching Qt base and tools packages
- **SDL2:** Install via vcpkg (`vcpkg install sdl2`) or [libsdl.org](https://www.libsdl.org/)
- **PowerShell** or **Developer Command Prompt** for building

### Linux (Ubuntu/Debian)

```bash
# Core build tools
sudo apt install build-essential cmake git pkg-config

# C++23 compiler (GCC 13+)
sudo apt install g++-13 || sudo add-apt-repository ppa:ubuntu-toolchain-r/test && sudo apt update && sudo apt install g++-13

# Qt6
sudo apt install qt6-base-dev qt6-base-private-dev libqt6core6 libqt6gui6 libqt6widgets6 libqt6network6 qt6-tools-dev qt6-tools-dev-tools

# Vulkan
sudo apt install libvulkan-dev vulkan-validationlayers-dev spirv-tools glslang-tools

# SDL2
sudo apt install libsdl2-dev

# Other dependencies
sudo apt install libxxhash-dev
```

**Fedora / RHEL:**
```bash
sudo dnf install gcc-g++ cmake git qt6-qtbase-devel qt6-qtnetwork-devel \
    vulkan-loader-devel vulkan-tools glslang sdl2-devel xxhash-devel
```

**Arch Linux:**
```bash
sudo pacman -S base-devel cmake git qt6-base qt6-network vulkan-devel glslang sdl2 xxhash
```

### macOS

> **Important:** RPCS4 runs PS4 x86-64 code natively on the host CPU. It requires an **x86-64 Mac** (Intel-based). Apple Silicon (ARM64) is not supported at this time.

```bash
# Install Homebrew if not already installed
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"

# Install dependencies
brew install cmake qt6 vulkan-loader sdl2 xxhash
```

## Getting the Source

```bash
git clone --recursive https://github.com/rpcs4/rpcs4.git
cd rpcs4
```

If you already cloned without `--recursive`, initialize submodules:

```bash
git submodule update --init --recursive
```

## Building

### CMake Configuration

```bash
mkdir build && cd build
```

#### Windows (MSVC, x64 Native Tools Command Prompt)

```bash
cmake .. -G "Visual Studio 17 2022" -A x64 \
    -DCMAKE_PREFIX_PATH="C:/Qt/6.5.3/msvc2022_64"
```

#### Windows (MSVC, vcpkg)

```bash
cmake .. -G "Visual Studio 17 2022" -A x64 \
    -DCMAKE_TOOLCHAIN_FILE="C:/vcpkg/scripts/buildsystems/vcpkg.cmake"
```

#### Linux / macOS

```bash
cmake .. -DCMAKE_BUILD_TYPE=Release
```

#### Debug Build (All Platforms)

```bash
cmake .. -DCMAKE_BUILD_TYPE=Debug -DENABLE_USER_BUILD=OFF
```

### Compiling

```bash
# Use all available CPU cores
cmake --build . --parallel
```

Or specify a specific number of jobs:

```bash
cmake --build . --parallel 8
```

The resulting executable will be at:
- **Windows:** `build/bin/Debug/rpcs4.exe` or `build/bin/rpcs4.exe`
- **Linux:** `build/rpcs4`
- **macOS:** `build/rpcs4.app/Contents/MacOS/rpcs4` (if bundled) or `build/rpcs4`


On Windows, install SDL2 with `vcpkg install sdl2:x64-windows` (SDL2 2.0.14 or newer is required).

## Windows release packages

The GitHub Actions workflow builds the 64-bit Windows Release configuration with MSVC 2022. It stages the Qt runtime with `windeployqt`, includes `SDL2.dll`, and packages the official Microsoft Visual C++ Redistributable installer.

The workflow publishes two artifacts:
- `RPCS4-Setup-x64.exe` — Inno Setup installer, with English and Arabic installer languages.
- `RPCS4-Windows-x64-Portable.zip` — portable application folder, including the Visual C++ Redistributable installer.

To generate packages from this fork, enable GitHub Actions in the repository's Actions tab, then run the `CI` workflow against the `enhanced/qt-performance-dashboard` branch. The workflow artifacts appear on the run page. Pushing a `v*` tag also attaches both packages to a GitHub Release.

## Build Options

| Option | Default | Description |
|--------|---------|-------------|
| `CMAKE_BUILD_TYPE` | `Release` | Build type: Debug, Release, RelWithDebInfo, MinSizeRel |
| `ENABLE_USER_BUILD` | `OFF` | Disables debug logging for user builds |
| `ENABLE_RELEASE_BUILD` | `OFF` | Sets release version string |
| `ENABLE_NVIDIA_AFTERMATH` | `OFF` | Enables NVIDIA Nsight Aftermath GPU crash dumps (Windows, MSVC only) |

## Troubleshooting

### CMake cannot find Qt6

Make sure `Qt6_DIR` is set correctly:

```bash
cmake .. -DQt6_DIR=/path/to/Qt/6.5.3/gcc_64/lib/cmake/Qt6
```

Or set the `CMAKE_PREFIX_PATH`:

```bash
cmake .. -DCMAKE_PREFIX_PATH=/path/to/Qt/6.5.3/gcc_64
```

### CMake cannot find Vulkan

Install the Vulkan SDK and set `VULKAN_SDK`:

```bash
export VULKAN_SDK=/path/to/VulkanSDK/1.3.xxx
cmake ..
```

### SDL2 not found

SDL2 is optional but recommended. If not found, audio and input will not function. Install SDL2 or set include/library paths manually.

### Compiler errors about C++23

Ensure your compiler supports C++23:
- **MSVC:** Visual Studio 2022 17.5+ (use `/std:c++23`)
- **GCC:** GCC 13+ (`-std=c++23`)
- **Clang:** Clang 16+ (`-std=c++23`)

### Linker errors on Linux

If you get undefined reference errors, make sure you have all required libraries installed:

```bash
sudo apt install libvulkan-dev libsdl2-dev libxxhash-dev
```

### Git submodules are empty

The `Dependencies/` directory contains git submodules. If they are empty:

```bash
git submodule update --init --recursive
```
