# ============================================================================
# RPCS4 Core - Emulation Engine Static Library
# ============================================================================

# Core is a static library containing the PS4 emulation engine.
# Most of core uses only standard C++ and platform APIs.
# The Emulator.cpp wrapper uses Qt6 (QObject/signals/slots) for GUI integration.

# Enable AUTOMOC for the entire target so Emulator.cpp gets MOC processing
set(CMAKE_AUTOMOC ON)

# ----------------------------------------------------------------------------
# Collect C++ source files from the core emulation engine
# ----------------------------------------------------------------------------

# Root core/ .cpp files, EXCLUDING ChonkyStation4.cpp (the old CLI main)
file(GLOB CORE_ROOT_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)
list(FILTER CORE_ROOT_SOURCES EXCLUDE REGEX ".*ChonkyStation4\.cpp$")

# Common utilities
file(GLOB CORE_COMMON_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/Common/*.cpp)

# GCN (Graphics Core Next) - GPU command processing
file(GLOB CORE_GCN_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/GCN/*.cpp)

# GCN Shader - GPU shader decompilation
file(GLOB CORE_GCN_SHADER_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/GCN/Shader/*.cpp)

# GCN Vulkan Backend - Vulkan renderer implementation
file(GLOB CORE_GCN_VULKAN_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/GCN/Backends/Vulkan/*.cpp)

# GCN Vulkan NVIDIA - Nsight Aftermath integration
file(GLOB CORE_GCN_VULKAN_NVIDIA_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/GCN/Backends/Vulkan/NVIDIA/*.cpp)

# GCN Detiler - C sources for GNM texture detiling
file(GLOB CORE_GCN_DETILER_C_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/GCN/Detiler/*.c)

# GCN Detiler GNM - C sources for GNM data format handling
file(GLOB CORE_GCN_DETILER_GNM_C_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/GCN/Detiler/gnm/*.c)

# Dependency sources
file(GLOB DEP_PTHREAD_WIN32_SOURCES
    ${CMAKE_SOURCE_DIR}/Dependencies/pthread-win32/pthread-JMP.c
)
file(GLOB DEP_XXHASH_SOURCES ${CMAKE_SOURCE_DIR}/Dependencies/xxHash/xxhash.c)
file(GLOB DEP_MINIZ_SOURCES
    ${CMAKE_SOURCE_DIR}/Dependencies/miniz/miniz.c
    ${CMAKE_SOURCE_DIR}/Dependencies/miniz/miniz_tinfl.c
    ${CMAKE_SOURCE_DIR}/Dependencies/miniz/miniz_tdef.c
    ${CMAKE_SOURCE_DIR}/Dependencies/miniz/miniz_zip.c
)
file(GLOB DEP_ZYDIS_SOURCES
    ${CMAKE_SOURCE_DIR}/Dependencies/zydis/src/*.c
    ${CMAKE_SOURCE_DIR}/Dependencies/zydis/dependencies/zycore/src/*.c
    ${CMAKE_SOURCE_DIR}/Dependencies/zydis/dependencies/zycore/src/API/*.c
)
file(GLOB DEP_LIBCO_SOURCES
    ${CMAKE_SOURCE_DIR}/Dependencies/cppco/thirdparty/libco/libco.c
)

# Loaders - ELF, App, SFO, Linker
file(GLOB CORE_LOADERS_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/Loaders/*.cpp)
file(GLOB CORE_LOADERS_ELF_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/Loaders/ELF/*.cpp)
file(GLOB CORE_LOADERS_LINKER_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/Loaders/Linker/*.cpp)
file(GLOB CORE_LOADERS_APP_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/Loaders/App/*.cpp)
file(GLOB CORE_LOADERS_SFO_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/Loaders/SFO/*.cpp)

# OS - Operating system emulation
file(GLOB CORE_OS_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/OS/*.cpp)

# OS Libraries - HLE implementation of PS4 system libraries
file(GLOB CORE_OS_KERNEL_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/OS/Libraries/Kernel/*.cpp)
file(GLOB CORE_OS_KERNEL_PTHREAD_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/OS/Libraries/Kernel/pthread/*.cpp)
file(GLOB CORE_OS_VIDEOOUT_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/OS/Libraries/SceVideoOut/*.cpp)
file(GLOB CORE_OS_GNM_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/OS/Libraries/SceGnmDriver/*.cpp)
file(GLOB CORE_OS_AUDIOOUT_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/OS/Libraries/SceAudioOut/*.cpp)
file(GLOB CORE_OS_PAD_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/OS/Libraries/ScePad/*.cpp)
file(GLOB CORE_OS_SYSTEMSERVICE_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/OS/Libraries/SceSystemService/*.cpp)
file(GLOB CORE_OS_USERSERVICE_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/OS/Libraries/SceUserService/*.cpp)
file(GLOB CORE_OS_SYSMODULE_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/OS/Libraries/SceSysmodule/*.cpp)
file(GLOB CORE_OS_SAVEDATA_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/OS/Libraries/SceSaveData/*.cpp)
file(GLOB CORE_OS_NPMANAGER_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/OS/Libraries/SceNpManager/*.cpp)
file(GLOB CORE_OS_RTC_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/OS/Libraries/SceRtc/*.cpp)
file(GLOB CORE_OS_NET_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/OS/Libraries/SceNet/*.cpp)
file(GLOB CORE_OS_RANDOM_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/OS/Libraries/SceRandom/*.cpp)
file(GLOB CORE_OS_APPCONTENT_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/OS/Libraries/SceAppContent/*.cpp)
file(GLOB CORE_OS_ZLIB_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/OS/Libraries/SceZlib/*.cpp)
file(GLOB CORE_OS_COMPOSITE_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/OS/Libraries/SceComposite/*.cpp)

# Additional OS Libraries that were missing from the initial CMake
file(GLOB CORE_OS_AUDIO3D_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/OS/Libraries/SceAudio3d/*.cpp)
file(GLOB CORE_OS_AJM_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/OS/Libraries/SceAjm/*.cpp)
file(GLOB CORE_OS_SAVEDATA_DIALOG_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/OS/Libraries/SceSaveDataDialog/*.cpp)
file(GLOB CORE_OS_VIDEODEC_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/OS/Libraries/SceVideodec/*.cpp)
file(GLOB CORE_OS_PLAYGO_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/OS/Libraries/ScePlayGo/*.cpp)
file(GLOB CORE_OS_REGMGR_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/OS/Libraries/SceRegMgr/*.cpp)
file(GLOB CORE_OS_MBUS_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/OS/Libraries/SceMbus/*.cpp)
file(GLOB CORE_OS_NP_MATCHING_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/OS/Libraries/SceNpMatching/*.cpp)
file(GLOB CORE_OS_NP_SCORE_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/OS/Libraries/SceNpScore/*.cpp)
file(GLOB CORE_OS_NP_TROPHY_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/OS/Libraries/SceNpTrophy/*.cpp)
file(GLOB CORE_OS_NP_WEBAPI_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/OS/Libraries/SceNpWebApi/*.cpp)

# PSN - PlayStation Network providers
file(GLOB CORE_PSN_RCN4_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/PSN/Providers/RPCN4/*.cpp)

# Emulator wrapper (QObject-based controller for GUI)
set(CORE_EMULATOR_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/Emulator.cpp)

# ----------------------------------------------------------------------------
# Aggregate all sources
# ----------------------------------------------------------------------------
set(ALL_CORE_SOURCES
    ${CORE_ROOT_SOURCES}
    ${CORE_COMMON_SOURCES}
    $<$<BOOL:${WIN32}>:${DEP_PTHREAD_WIN32_SOURCES}>
    ${DEP_XXHASH_SOURCES}
    ${DEP_MINIZ_SOURCES}
    ${DEP_ZYDIS_SOURCES}
    ${DEP_LIBCO_SOURCES}
    ${CORE_GCN_SOURCES}
    ${CORE_GCN_SHADER_SOURCES}
    ${CORE_GCN_VULKAN_SOURCES}
    ${CORE_GCN_VULKAN_NVIDIA_SOURCES}
    ${CORE_GCN_DETILER_C_SOURCES}
    ${CORE_GCN_DETILER_GNM_C_SOURCES}
    ${CORE_LOADERS_SOURCES}
    ${CORE_LOADERS_ELF_SOURCES}
    ${CORE_LOADERS_LINKER_SOURCES}
    ${CORE_LOADERS_APP_SOURCES}
    ${CORE_LOADERS_SFO_SOURCES}
    ${CORE_OS_SOURCES}
    ${CORE_OS_KERNEL_SOURCES}
    ${CORE_OS_KERNEL_PTHREAD_SOURCES}
    ${CORE_OS_VIDEOOUT_SOURCES}
    ${CORE_OS_GNM_SOURCES}
    ${CORE_OS_AUDIOOUT_SOURCES}
    ${CORE_OS_PAD_SOURCES}
    ${CORE_OS_SYSTEMSERVICE_SOURCES}
    ${CORE_OS_USERSERVICE_SOURCES}
    ${CORE_OS_SYSMODULE_SOURCES}
    ${CORE_OS_SAVEDATA_SOURCES}
    ${CORE_OS_NPMANAGER_SOURCES}
    ${CORE_OS_RTC_SOURCES}
    ${CORE_OS_NET_SOURCES}
    ${CORE_OS_RANDOM_SOURCES}
    ${CORE_OS_APPCONTENT_SOURCES}
    ${CORE_OS_ZLIB_SOURCES}
    ${CORE_OS_COMPOSITE_SOURCES}
    ${CORE_OS_AUDIO3D_SOURCES}
    ${CORE_OS_AJM_SOURCES}
    ${CORE_OS_SAVEDATA_DIALOG_SOURCES}
    ${CORE_OS_VIDEODEC_SOURCES}
    ${CORE_OS_PLAYGO_SOURCES}
    ${CORE_OS_REGMGR_SOURCES}
    ${CORE_OS_MBUS_SOURCES}
    ${CORE_OS_NP_MATCHING_SOURCES}
    ${CORE_OS_NP_SCORE_SOURCES}
    ${CORE_OS_NP_TROPHY_SOURCES}
    ${CORE_OS_NP_WEBAPI_SOURCES}
    ${CORE_PSN_RCN4_SOURCES}
    ${CORE_EMULATOR_SOURCES}
)

# Remove duplicates (in case GLOB picked up any)
list(REMOVE_DUPLICATES ALL_CORE_SOURCES)

# Generate dummy miniz_export.h in build directory to avoid modifying miniz submodule
file(WRITE "${CMAKE_BINARY_DIR}/miniz_export.h" "#pragma once\n#define MINIZ_EXPORT\n")

# ----------------------------------------------------------------------------
# Build the static library
# ----------------------------------------------------------------------------
add_library(rpcs4_core STATIC ${ALL_CORE_SOURCES})

# Include paths for the core (uses angle-bracket includes like <Common.hpp>)
target_include_directories(rpcs4_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/Common
    ${DEP_INCLUDE_DIRS}
    ${CMAKE_BINARY_DIR}
)

# Link against dependencies
if(SDL2_FOUND)
    target_include_directories(rpcs4_core PRIVATE ${SDL2_INCLUDE_DIRS})
    target_link_libraries(rpcs4_core PRIVATE ${SDL2_LIBRARIES})
endif()

if(TARGET glslang::glslang)
    target_link_libraries(rpcs4_core PUBLIC
        glslang::glslang
        glslang::SPIRV
        glslang::glslang-default-resource-limits
    )
elseif(TARGET glslang)
    target_link_libraries(rpcs4_core PUBLIC
        glslang
        SPIRV
        glslang-default-resource-limits
    )
endif()

target_link_libraries(rpcs4_core PUBLIC
    Vulkan::Vulkan
)

# Qt6::Core is needed for Emulator.cpp (QObject, signals/slots, MOC)
target_link_libraries(rpcs4_core PRIVATE
    Qt6::Core
)

if(UNIX AND NOT APPLE)
    target_link_libraries(rpcs4_core PUBLIC Threads::Threads dl rt)
elseif(APPLE)
    target_link_libraries(rpcs4_core PUBLIC Threads::Threads dl)
endif()

if(WIN32)
    target_link_libraries(rpcs4_core PUBLIC Ws2_32)
endif()

# ----------------------------------------------------------------------------
# Compiler options
# ----------------------------------------------------------------------------

# Core compilation flags
target_compile_features(rpcs4_core PUBLIC cxx_std_23)

target_compile_options(rpcs4_core PRIVATE
    $<$<CXX_COMPILER_ID:GNU>:-Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers>
    $<$<CXX_COMPILER_ID:Clang>:-Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers>
    $<$<CXX_COMPILER_ID:MSVC>:/W3>
)

# C files (Detiler, xxHash, Miniz, Zydis, libco) need C11 or C17
target_compile_features(rpcs4_core PRIVATE c_std_11)
set_source_files_properties(
    ${CORE_GCN_DETILER_C_SOURCES}
    ${CORE_GCN_DETILER_GNM_C_SOURCES}
    ${DEP_XXHASH_SOURCES}
    ${DEP_MINIZ_SOURCES}
    ${DEP_ZYDIS_SOURCES}
    ${DEP_LIBCO_SOURCES}
    ${DEP_PTHREAD_WIN32_SOURCES}
    PROPERTIES LANGUAGE C
)

# Windows-specific definitions
if(WIN32)
    target_compile_definitions(rpcs4_core PUBLIC
        NOMINMAX
        WIN32_LEAN_AND_MEAN
        _CRT_SECURE_NO_WARNINGS
        ZYDIS_STATIC_BUILD
        ZYCORE_STATIC_BUILD
        PTW32_STATIC_LIB
        PTW32_BUILD
        PTW32_ARCHAMD64
        HAVE_CONFIG_H
    )
endif()

# POSIX definitions
if(UNIX)
    target_compile_definitions(rpcs4_core PUBLIC
        _GNU_SOURCE
    )
endif()

target_compile_definitions(rpcs4_core PRIVATE
    MINIZ_EXPORT=
)

# Suppress some warnings in third-party-like code
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    # Suppress format-truncation warnings in GCN detiler C code
    set_source_files_properties(
        ${CORE_GCN_DETILER_C_SOURCES}
        ${CORE_GCN_DETILER_GNM_C_SOURCES}
        PROPERTIES COMPILE_FLAGS "-Wno-format-truncation -Wno-unused-function"
    )
endif()

message(STATUS "Core sources directory: ${CMAKE_CURRENT_SOURCE_DIR}")
