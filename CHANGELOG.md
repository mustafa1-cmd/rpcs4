# Changelog

All notable changes to RPCS4 will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added
- Initial Qt6 GUI application with main window, menus, toolbar, and status bar
- Game list table view with 8 columns (Icon, Title, Serial, Region, Firmware, Size, Compatibility, Status)
- Game grid view with card-style layout and cover art
- Settings dialog with 7 pages: CPU, GPU, Audio, Input, System, Network, Advanced
- Log window with level filtering and color-coded messages
- PKG install dialog with header parsing and progress tracking
- Firmware install dialog with version detection
- About dialog with version and Qt information
- Dark theme stylesheet (navy/purple/red palette)
- EmulatorController bridge between Qt GUI and core emulation engine
- QSettings-based configuration persistence (INI format, 80+ settings)
- SFO binary parser for game metadata extraction
- Automatic game directory scanning and library management
- Context menus for game list items
- Performance overlay support in advanced settings
- Cross-platform TLS initialization (Windows, Linux, macOS)

### Core
- GCN ISA decompiler with GLSL/SPIR-V output
- Vulkan renderer with pipeline and shader caching
- Texture detiling support for PS4 tile modes
- 30+ HLE PS4 system libraries (Kernel, SceGnmDriver, SceVideoOut, SceAudioOut, ScePad, etc.)
- ELF/SELF loader with code patching support
- Linker for module resolution and symbol binding
- Threading subsystem with pthread emulation
- Filesystem HLE with virtual path mapping
- RPCN4 PSN provider interface

## [0.1.0] - 2024-01-01

### Added
- Project scaffolded from ChonkyStation4 emulation core
- Initial CMake build system
- Core static library (`rpcs4_core`) with Vulkan rendering backend
- Basic HLE for kernel, threading, audio, and video output

[Unreleased]: https://github.com/rpcs4/rpcs4/compare/master...HEAD
[0.1.0]: https://github.com/rpcs4/rpcs4/releases/tag/v0.1.0
