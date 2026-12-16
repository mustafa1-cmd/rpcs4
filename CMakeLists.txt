# ============================================================================
# RPCS4 - PlayStation 4 Emulator
# CMake Build Configuration
# ============================================================================

cmake_minimum_required(VERSION 3.22)

project(rpcs4
    VERSION 20260820
    DESCRIPTION "PlayStation 4 Emulator with Qt6 GUI"
    LANGUAGES CXX C
)

# ----------------------------------------------------------------------------
# C++ Standard
# ----------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ----------------------------------------------------------------------------
# Build Type Configuration
# ----------------------------------------------------------------------------
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Release" CACHE STRING "Build type" FORCE)
endif()
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")

# LTO for Release builds
if(CMAKE_BUILD_TYPE STREQUAL "Release")
    include(CheckIPOSupported)
    check_ipo_supported(RESULT lto_supported OUTPUT lto_error)
    if(lto_supported)
        message(STATUS "LTO enabled for Release build")
        set(CMAKE_INTERPROCEDURAL_OPTIMIZATION ON)
    else()
        message(WARNING "LTO is not supported: ${lto_error}")
    endif()
endif()

# ----------------------------------------------------------------------------
# Output Directories
# ----------------------------------------------------------------------------
if(WIN32)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
endif()

# ----------------------------------------------------------------------------
# Find Qt6
# ----------------------------------------------------------------------------
find_package(Qt6 REQUIRED COMPONENTS Core Widgets Gui Network LinguistTools)
message(STATUS "Qt6 found: ${Qt6_DIR}")

# ----------------------------------------------------------------------------
# Find Vulkan
# ----------------------------------------------------------------------------
find_package(Vulkan REQUIRED)
message(STATUS "Vulkan found: ${Vulkan_INCLUDE_DIRS}")

# ----------------------------------------------------------------------------
# Find SDL2
# ----------------------------------------------------------------------------
# Try pkg-config first, fall back to find_package
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(SDL2 QUIET sdl2>=2.0.14)
endif()
if(NOT SDL2_FOUND)
    # Prefer the imported target exported by vcpkg on Windows.
    find_package(SDL2 2.0.14 CONFIG QUIET)
    if(SDL2_FOUND)
        if(TARGET SDL2::SDL2)
            set(SDL2_LIBRARIES SDL2::SDL2)
        elseif(TARGET SDL2::SDL2-static)
            set(SDL2_LIBRARIES SDL2::SDL2-static)
        endif()
    endif()
endif()
if(NOT SDL2_FOUND)
    message(FATAL_ERROR "SDL2 >= 2.0.14 is required for DualSense HIDAPI, controller sensors, and audio support.")
endif()

# ----------------------------------------------------------------------------
# Find pthreads (POSIX)
# ----------------------------------------------------------------------------
if(UNIX)
    find_package(Threads REQUIRED)
endif()

# ----------------------------------------------------------------------------
# Dependency Include Directories
# All git submodules live under Dependencies/
# ----------------------------------------------------------------------------
set(DEP_INCLUDE_DIRS
    ${CMAKE_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/core
    ${CMAKE_SOURCE_DIR}/Dependencies
    ${CMAKE_SOURCE_DIR}/Dependencies/CLI11
    ${CMAKE_SOURCE_DIR}/Dependencies/ELFIO
    ${CMAKE_SOURCE_DIR}/Dependencies/TinySHA1
    ${CMAKE_SOURCE_DIR}/Dependencies/xbyak
    ${CMAKE_SOURCE_DIR}/Dependencies/xxHash
    ${CMAKE_SOURCE_DIR}/Dependencies/cpp-httplib
    ${CMAKE_SOURCE_DIR}/Dependencies/asio/asio/include
    ${CMAKE_SOURCE_DIR}/Dependencies/cppco/include
    ${CMAKE_SOURCE_DIR}/Dependencies/cppco/thirdparty/libco
    ${CMAKE_SOURCE_DIR}/Dependencies/miniz
    ${CMAKE_SOURCE_DIR}/Dependencies/VulkanMemoryAllocator/include
    ${CMAKE_SOURCE_DIR}/Dependencies/glslang
    ${CMAKE_SOURCE_DIR}/Dependencies/glslang/glslang
    ${CMAKE_SOURCE_DIR}/Dependencies/Dolphin
    ${CMAKE_SOURCE_DIR}/Dependencies/zydis/include
    ${CMAKE_SOURCE_DIR}/Dependencies/zydis/src
    ${CMAKE_SOURCE_DIR}/Dependencies/zydis/dependencies/zycore/include
    ${CMAKE_SOURCE_DIR}/Dependencies/nvidia_aftermath/include
)

if(WIN32)
    list(APPEND DEP_INCLUDE_DIRS ${CMAKE_SOURCE_DIR}/Dependencies/pthread-win32)
endif()

# Filter out non-existent directories to avoid CMake warnings
set(FILTERED_DEP_INCLUDE_DIRS "")
foreach(_dir ${DEP_INCLUDE_DIRS})
    if(EXISTS "${_dir}")
        list(APPEND FILTERED_DEP_INCLUDE_DIRS "${_dir}")
    endif()
endforeach()
set(DEP_INCLUDE_DIRS ${FILTERED_DEP_INCLUDE_DIRS})

# ----------------------------------------------------------------------------
# Submodule Dependencies
# ----------------------------------------------------------------------------
set(ENABLE_GLSLANG_BINARIES OFF CACHE BOOL "" FORCE)
set(GLSLANG_TESTS OFF CACHE BOOL "" FORCE)
set(ENABLE_OPT OFF CACHE BOOL "" FORCE)
find_package(glslang CONFIG QUIET)
if(NOT glslang_FOUND AND EXISTS "${CMAKE_SOURCE_DIR}/Dependencies/glslang/CMakeLists.txt")
    add_subdirectory(Dependencies/glslang)
endif()

# ----------------------------------------------------------------------------
# Core Static Library
# ----------------------------------------------------------------------------
add_subdirectory(core)

# ----------------------------------------------------------------------------
# GUI Executable
# ----------------------------------------------------------------------------

# Enable AUTOMOC globally so Qt moc processing runs on all targets
set(CMAKE_AUTOMOC ON)

# Collect ALL .cpp source files from src/ recursively.
# Only .cpp files are compiled; .hpp headers are found via include paths.
file(GLOB_RECURSE GUI_SOURCES ${CMAKE_SOURCE_DIR}/src/*.cpp)

# Qt6 Resources
set(RESOURCE_FILE ${CMAKE_SOURCE_DIR}/resources/resources.qrc)
qt6_add_resources(RPCS4_RESOURCES ${RESOURCE_FILE})

qt6_add_executable(rpcs4
    ${GUI_SOURCES}
    ${RPCS4_RESOURCES}
)

# Compile and embed the Arabic Qt translation catalog in the executable.
qt_add_translations(rpcs4
    TS_FILES ${CMAKE_SOURCE_DIR}/translations/rpcs4_ar.ts
    RESOURCE_PREFIX "/i18n"
)

# GUI include paths - src/ is the root for all #include "gui/..." etc.
target_include_directories(rpcs4 PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

# Link against core library and Qt6
target_link_libraries(rpcs4 PRIVATE
    rpcs4_core
    Qt6::Core
    Qt6::Widgets
    Qt6::Gui
    Qt6::Network
)

# Platform-specific libraries
if(WIN32)
    target_link_libraries(rpcs4 PRIVATE Ws2_32)
endif()

if(UNIX AND NOT APPLE)
    target_link_libraries(rpcs4 PRIVATE Threads::Threads dl rt)
elseif(APPLE)
    target_link_libraries(rpcs4 PRIVATE Threads::Threads dl)
endif()

# Compiler flags
target_compile_options(rpcs4 PRIVATE
    $<$<CXX_COMPILER_ID:GNU>:-Wall -Wextra -Wno-unused-parameter>
    $<$<CXX_COMPILER_ID:Clang>:-Wall -Wextra -Wno-unused-parameter>
    $<$<CXX_COMPILER_ID:MSVC>:/W3>
)

# Windows-specific definitions
if(WIN32)
    target_compile_definitions(rpcs4 PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
endif()

# ----------------------------------------------------------------------------
# Install Targets
# ----------------------------------------------------------------------------
if(WIN32)
    install(TARGETS rpcs4 RUNTIME DESTINATION bin)
elseif(APPLE)
    install(TARGETS rpcs4 RUNTIME DESTINATION bin)
else()
    install(TARGETS rpcs4 RUNTIME DESTINATION bin)
endif()

# ----------------------------------------------------------------------------
# Summary
# ----------------------------------------------------------------------------
message(STATUS "")
message(STATUS "=== RPCS4 Build Configuration ===")
message(STATUS "  Version:     ${PROJECT_VERSION}")
message(STATUS "  Build Type:  ${CMAKE_BUILD_TYPE}")
message(STATUS "  C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "  Qt6:         ${Qt6_VERSION}")
message(STATUS "  Vulkan:      ${Vulkan_VERSION}")
message(STATUS "=================================")
message(STATUS "")
