// SPDX-FileCopyrightText: 2024 RPCS4 Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QString>
#include <QSettings>
#include <QMutex>

// ============================================================================
// EmuSettings - Centralized configuration persistence using QSettings (INI)
// ============================================================================
//
// All emulator settings are accessed through this singleton. Values are
// persisted to an INI file managed by QSettings, using the organization
// "RPCS4" and application name "RPCS4".
//
// Thread safety: All getter/setter pairs are protected by a QMutex so the
// configuration can be safely read/written from emulation threads.
//

class EmuSettings {
public:
    // ------------------------------------------------------------------------
    // Enumerations
    // ------------------------------------------------------------------------

    // GPU Backend selection
    enum class GpuBackend {
        Vulkan,
        DirectX12,
        OpenGL,
    };

    // Renderer (currently only Vulkan is supported)
    enum class Renderer {
        Vulkan,
    };

    // Internal resolution multiplier
    enum class ResolutionScale {
        Native,  // 1x
        x2,      // 2x
        x3,      // 3x
        x4,      // 4x
    };

    // Display aspect ratio
    enum class AspectRatio {
        Automatic,
        _16x9,
        _4x3,
    };

    // Vertical synchronization mode
    enum class VSyncMode {
        Off,
        On,
        Mailbox,
    };

    // Shader compilation strategy
    enum class ShaderCompilationMode {
        Asynchronous,
        Synchronous,
        AsyncWithSkip,
    };

    // Anti-aliasing mode
    enum class AntiAliasingMode {
        Auto,
        None,
        FXAA,
        MSAA_2x,
        MSAA_4x,
        MSAA_8x,
    };

    // Anisotropic filtering mode
    enum class AnisotropicFilteringMode {
        Auto,
        None,
        x2,
        x4,
        x8,
        x16,
    };

    // Audio output backend
    enum class AudioBackend {
        Cubeb,
        SDL2,
    };

    // CPU execution backend
    enum class CpuBackend {
        Native,
        Recompiler,
    };

    // Thread scheduling policy
    enum class ThreadScheduler {
        OS,
        RPCS4,
    };

    // PPU/SPU instruction decoder
    enum class DecoderMode {
        LLVM,
        ASMJIT,
        Interpreter,
    };

    // Log verbosity level
    enum class LogLevel {
        Trace,
        Debug,
        Info,
        Warning,
        Error,
    };

    // Game list display mode
    enum class GameViewMode {
        List,
        Grid,
        Compact,
    };

    // Game list sort column
    enum class SortColumn {
        Name,
        Serial,
        Version,
        Firmware,
        LastPlayed,
        PlayTime,
    };

    // Game compatibility rating
    enum class CompatibilityStatus {
        Unknown,
        Nothing,
        Intro,
        Loadable,
        Ingame,
        Playable,
    };

    // ------------------------------------------------------------------------
    // Singleton access
    // ------------------------------------------------------------------------

    static EmuSettings& instance();

    // ------------------------------------------------------------------------
    // Core paths
    // ------------------------------------------------------------------------

    QString gameInstallDir() const;
    void setGameInstallDir(const QString& dir);

    QString systemDir() const;
    void setSystemDir(const QString& dir);

    QString systemExDir() const;
    void setSystemExDir(const QString& dir);

    QString sysmodulesDir() const;
    void setSysmodulesDir(const QString& dir);

    QString userDataDir() const;

    // ------------------------------------------------------------------------
    // GPU settings
    // ------------------------------------------------------------------------

    GpuBackend gpuBackend() const;
    void setGpuBackend(GpuBackend backend);

    int resolutionWidth() const;
    int resolutionHeight() const;
    void setResolution(int w, int h);

    float resolutionScale() const;
    void setResolutionScale(float scale);

    AspectRatio aspectRatio() const;
    void setAspectRatio(AspectRatio ratio);

    VSyncMode vSync() const;
    void setVSync(VSyncMode mode);

    ShaderCompilationMode shaderCompilation() const;
    void setShaderCompilation(ShaderCompilationMode mode);

    bool shaderCacheEnabled() const;
    void setShaderCacheEnabled(bool enabled);

    AntiAliasingMode antiAliasing() const;
    void setAntiAliasing(AntiAliasingMode mode);

    AnisotropicFilteringMode anisotropicFiltering() const;
    void setAnisotropicFiltering(AnisotropicFilteringMode mode);

    bool fullScreenMode() const;
    void setFullScreenMode(bool enabled);

    // ------------------------------------------------------------------------
    // CPU settings
    // ------------------------------------------------------------------------

    CpuBackend cpuBackend() const;
    void setCpuBackend(CpuBackend backend);

    ThreadScheduler threadScheduler() const;
    void setThreadScheduler(ThreadScheduler scheduler);

    bool enableFastMemory() const;
    void setEnableFastMemory(bool enabled);

    bool enableThreadAffinity() const;
    void setEnableThreadAffinity(bool enabled);

    bool enableUnsafeOptimizations() const;
    void setEnableUnsafeOptimizations(bool enabled);

    // ------------------------------------------------------------------------
    // Audio settings
    // ------------------------------------------------------------------------

    AudioBackend audioBackend() const;
    void setAudioBackend(AudioBackend backend);

    int masterVolume() const;
    void setMasterVolume(int volume);  // 0-100

    bool audioEnabled() const;
    void setAudioEnabled(bool enabled);

    int audioBufferMs() const;
    void setAudioBufferMs(int ms);

    QString audioOutputDevice() const;
    void setAudioOutputDevice(const QString& device);

    // ------------------------------------------------------------------------
    // System settings
    // ------------------------------------------------------------------------

    QString consoleLanguage() const;
    void setConsoleLanguage(const QString& lang);

    QString consoleRegion() const;
    void setConsoleRegion(const QString& region);

    int userId() const;
    void setUserId(int id);

    // ------------------------------------------------------------------------
    // Network settings
    // ------------------------------------------------------------------------

    bool enableNetwork() const;
    void setEnableNetwork(bool enabled);

    // ------------------------------------------------------------------------
    // Advanced / Debug settings
    // ------------------------------------------------------------------------

    bool debugOutput() const;
    void setDebugOutput(bool enabled);

    bool enableValidationLayers() const;
    void setEnableValidationLayers(bool enabled);

    bool debugGpu() const;
    void setDebugGpu(bool enabled);

    bool debugCpu() const;
    void setDebugCpu(bool enabled);

    bool logSpuTranslation() const;
    void setLogSpuTranslation(bool enabled);

    bool disableCrashHandler() const;
    void setDisableCrashHandler(bool enabled);

    bool performanceOverlay() const;
    void setPerformanceOverlay(bool enabled);

    bool experimentalFeatures() const;
    void setExperimentalFeatures(bool enabled);

    bool lleSsl() const;
    void setLleSsl(bool enabled);

    int gpuDeviceId() const;
    void setGpuDeviceId(int id);

    // ------------------------------------------------------------------------
    // GPU Hacks (from original ChonkyStation4 config)
    // ------------------------------------------------------------------------

    bool copyCommandBuffers() const;
    void setCopyCommandBuffers(bool enabled);

    bool skipAsyncCompute() const;
    void setSkipAsyncCompute(bool enabled);

    bool skipWaitRegMem() const;
    void setSkipWaitRegMem(bool enabled);

    bool disableGnmDetilerTextureSize() const;
    void setDisableGnmDetilerTextureSize(bool enabled);

    bool disableSgprInitHack() const;
    void setDisableSgprInitHack(bool enabled);

    bool clampGpuBuffers() const;
    void setClampGpuBuffers(bool enabled);

    bool skipBindlessBuffers() const;
    void setSkipBindlessBuffers(bool enabled);

    bool forceInitSceCompositor() const;
    void setForceInitSceCompositor(bool enabled);

    // ------------------------------------------------------------------------
    // UI settings
    // ------------------------------------------------------------------------

    GameViewMode gameViewMode() const;
    void setGameViewMode(GameViewMode mode);

    SortColumn sortColumn() const;
    void setSortColumn(SortColumn column);

    Qt::SortOrder sortOrder() const;
    void setSortOrder(Qt::SortOrder order);

    bool showHiddenGames() const;
    void setShowHiddenGames(bool show);

    bool showToolbar() const;
    void setShowToolbar(bool show);

    bool showStatusBar() const;
    void setShowStatusBar(bool show);

    QString windowGeometry() const;
    void setWindowGeometry(const QString& geometry);

    // ------------------------------------------------------------------------
    // Firmware info
    // ------------------------------------------------------------------------

    QString firmwareVersion() const;
    void setFirmwareVersion(const QString& version);

    bool firmwareInstalled() const;
    void setFirmwareInstalled(bool installed);

    // ------------------------------------------------------------------------
    // Persistence
    // ------------------------------------------------------------------------

    void load();
    void save();

private:
    EmuSettings();
    EmuSettings(const EmuSettings&) = delete;
    EmuSettings& operator=(const EmuSettings&) = delete;

    QSettings m_settings;
    mutable QMutex m_mutex;
};
