// SPDX-FileCopyrightText: 2024 RPCS4 Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "config.hpp"

#include <QCoreApplication>
#include <QMutexLocker>
#include <QStandardPaths>

// ============================================================================
// Helper: convert enum values to/from strings for QSettings serialization
// ============================================================================

namespace {

// ---- GPU Backend ----
QString gpuBackendToString(EmuSettings::GpuBackend v) {
  switch (v) {
  case EmuSettings::GpuBackend::Vulkan:
    return QStringLiteral("Vulkan");
  case EmuSettings::GpuBackend::DirectX12:
    return QStringLiteral("DirectX12");
  case EmuSettings::GpuBackend::OpenGL:
    return QStringLiteral("OpenGL");
  }
  return QStringLiteral("Vulkan");
}

EmuSettings::GpuBackend stringToGpuBackend(const QString &s) {
  if (s == QLatin1String("DirectX12"))
    return EmuSettings::GpuBackend::DirectX12;
  if (s == QLatin1String("OpenGL"))
    return EmuSettings::GpuBackend::OpenGL;
  return EmuSettings::GpuBackend::Vulkan;
}

// ---- Resolution Scale ----
QString resolutionScaleToString(EmuSettings::ResolutionScale v) {
  switch (v) {
  case EmuSettings::ResolutionScale::Native:
    return QStringLiteral("Native");
  case EmuSettings::ResolutionScale::x2:
    return QStringLiteral("x2");
  case EmuSettings::ResolutionScale::x3:
    return QStringLiteral("x3");
  case EmuSettings::ResolutionScale::x4:
    return QStringLiteral("x4");
  }
  return QStringLiteral("Native");
}

EmuSettings::ResolutionScale stringToResolutionScale(const QString &s) {
  if (s == QLatin1String("x2"))
    return EmuSettings::ResolutionScale::x2;
  if (s == QLatin1String("x3"))
    return EmuSettings::ResolutionScale::x3;
  if (s == QLatin1String("x4"))
    return EmuSettings::ResolutionScale::x4;
  return EmuSettings::ResolutionScale::Native;
}

// ---- Aspect Ratio ----
QString aspectRatioToString(EmuSettings::AspectRatio v) {
  switch (v) {
  case EmuSettings::AspectRatio::Automatic:
    return QStringLiteral("Automatic");
  case EmuSettings::AspectRatio::_16x9:
    return QStringLiteral("16:9");
  case EmuSettings::AspectRatio::_4x3:
    return QStringLiteral("4:3");
  }
  return QStringLiteral("Automatic");
}

EmuSettings::AspectRatio stringToAspectRatio(const QString &s) {
  if (s == QLatin1String("16:9"))
    return EmuSettings::AspectRatio::_16x9;
  if (s == QLatin1String("4:3"))
    return EmuSettings::AspectRatio::_4x3;
  return EmuSettings::AspectRatio::Automatic;
}

// ---- VSync ----
QString vSyncModeToString(EmuSettings::VSyncMode v) {
  switch (v) {
  case EmuSettings::VSyncMode::Off:
    return QStringLiteral("Off");
  case EmuSettings::VSyncMode::On:
    return QStringLiteral("On");
  case EmuSettings::VSyncMode::Mailbox:
    return QStringLiteral("Mailbox");
  }
  return QStringLiteral("On");
}

EmuSettings::VSyncMode stringToVSyncMode(const QString &s) {
  if (s == QLatin1String("Off"))
    return EmuSettings::VSyncMode::Off;
  if (s == QLatin1String("Mailbox"))
    return EmuSettings::VSyncMode::Mailbox;
  return EmuSettings::VSyncMode::On;
}

// ---- Shader Compilation ----
QString shaderCompilationToString(EmuSettings::ShaderCompilationMode v) {
  switch (v) {
  case EmuSettings::ShaderCompilationMode::Asynchronous:
    return QStringLiteral("Asynchronous");
  case EmuSettings::ShaderCompilationMode::Synchronous:
    return QStringLiteral("Synchronous");
  case EmuSettings::ShaderCompilationMode::AsyncWithSkip:
    return QStringLiteral("AsyncWithSkip");
  }
  return QStringLiteral("Asynchronous");
}

EmuSettings::ShaderCompilationMode stringToShaderCompilation(const QString &s) {
  if (s == QLatin1String("Synchronous"))
    return EmuSettings::ShaderCompilationMode::Synchronous;
  if (s == QLatin1String("AsyncWithSkip"))
    return EmuSettings::ShaderCompilationMode::AsyncWithSkip;
  return EmuSettings::ShaderCompilationMode::Asynchronous;
}

// ---- Anti-Aliasing ----
QString antiAliasingToString(EmuSettings::AntiAliasingMode v) {
  switch (v) {
  case EmuSettings::AntiAliasingMode::Auto:
    return QStringLiteral("Auto");
  case EmuSettings::AntiAliasingMode::None:
    return QStringLiteral("None");
  case EmuSettings::AntiAliasingMode::FXAA:
    return QStringLiteral("FXAA");
  case EmuSettings::AntiAliasingMode::MSAA_2x:
    return QStringLiteral("MSAA_2x");
  case EmuSettings::AntiAliasingMode::MSAA_4x:
    return QStringLiteral("MSAA_4x");
  case EmuSettings::AntiAliasingMode::MSAA_8x:
    return QStringLiteral("MSAA_8x");
  }
  return QStringLiteral("Auto");
}

EmuSettings::AntiAliasingMode stringToAntiAliasing(const QString &s) {
  if (s == QLatin1String("None"))
    return EmuSettings::AntiAliasingMode::None;
  if (s == QLatin1String("FXAA"))
    return EmuSettings::AntiAliasingMode::FXAA;
  if (s == QLatin1String("MSAA_2x"))
    return EmuSettings::AntiAliasingMode::MSAA_2x;
  if (s == QLatin1String("MSAA_4x"))
    return EmuSettings::AntiAliasingMode::MSAA_4x;
  if (s == QLatin1String("MSAA_8x"))
    return EmuSettings::AntiAliasingMode::MSAA_8x;
  return EmuSettings::AntiAliasingMode::Auto;
}

// ---- Anisotropic Filtering ----
QString anisotropicFilteringToString(EmuSettings::AnisotropicFilteringMode v) {
  switch (v) {
  case EmuSettings::AnisotropicFilteringMode::Auto:
    return QStringLiteral("Auto");
  case EmuSettings::AnisotropicFilteringMode::None:
    return QStringLiteral("None");
  case EmuSettings::AnisotropicFilteringMode::x2:
    return QStringLiteral("x2");
  case EmuSettings::AnisotropicFilteringMode::x4:
    return QStringLiteral("x4");
  case EmuSettings::AnisotropicFilteringMode::x8:
    return QStringLiteral("x8");
  case EmuSettings::AnisotropicFilteringMode::x16:
    return QStringLiteral("x16");
  }
  return QStringLiteral("Auto");
}

EmuSettings::AnisotropicFilteringMode
stringToAnisotropicFiltering(const QString &s) {
  if (s == QLatin1String("None"))
    return EmuSettings::AnisotropicFilteringMode::None;
  if (s == QLatin1String("x2"))
    return EmuSettings::AnisotropicFilteringMode::x2;
  if (s == QLatin1String("x4"))
    return EmuSettings::AnisotropicFilteringMode::x4;
  if (s == QLatin1String("x8"))
    return EmuSettings::AnisotropicFilteringMode::x8;
  if (s == QLatin1String("x16"))
    return EmuSettings::AnisotropicFilteringMode::x16;
  return EmuSettings::AnisotropicFilteringMode::Auto;
}

// ---- Audio Backend ----
QString audioBackendToString(EmuSettings::AudioBackend v) {
  switch (v) {
  case EmuSettings::AudioBackend::Cubeb:
    return QStringLiteral("Cubeb");
  case EmuSettings::AudioBackend::SDL2:
    return QStringLiteral("SDL2");
  }
  return QStringLiteral("Cubeb");
}

EmuSettings::AudioBackend stringToAudioBackend(const QString &s) {
  if (s == QLatin1String("SDL2"))
    return EmuSettings::AudioBackend::SDL2;
  return EmuSettings::AudioBackend::Cubeb;
}

// ---- CPU Backend ----
QString cpuBackendToString(EmuSettings::CpuBackend v) {
  switch (v) {
  case EmuSettings::CpuBackend::Native:
    return QStringLiteral("Native");
  case EmuSettings::CpuBackend::Recompiler:
    return QStringLiteral("Recompiler");
  }
  return QStringLiteral("Native");
}

EmuSettings::CpuBackend stringToCpuBackend(const QString &s) {
  if (s == QLatin1String("Recompiler"))
    return EmuSettings::CpuBackend::Recompiler;
  return EmuSettings::CpuBackend::Native;
}

// ---- Thread Scheduler ----
QString threadSchedulerToString(EmuSettings::ThreadScheduler v) {
  switch (v) {
  case EmuSettings::ThreadScheduler::OS:
    return QStringLiteral("OS");
  case EmuSettings::ThreadScheduler::RPCS4:
    return QStringLiteral("RPCS4");
  }
  return QStringLiteral("OS");
}

EmuSettings::ThreadScheduler stringToThreadScheduler(const QString &s) {
  if (s == QLatin1String("RPCS4"))
    return EmuSettings::ThreadScheduler::RPCS4;
  return EmuSettings::ThreadScheduler::OS;
}

// ---- Game View Mode ----
QString gameViewModeToString(EmuSettings::GameViewMode v) {
  switch (v) {
  case EmuSettings::GameViewMode::List:
    return QStringLiteral("List");
  case EmuSettings::GameViewMode::Grid:
    return QStringLiteral("Grid");
  case EmuSettings::GameViewMode::Compact:
    return QStringLiteral("Compact");
  }
  return QStringLiteral("List");
}

EmuSettings::GameViewMode stringToGameViewMode(const QString &s) {
  if (s == QLatin1String("Grid"))
    return EmuSettings::GameViewMode::Grid;
  if (s == QLatin1String("Compact"))
    return EmuSettings::GameViewMode::Compact;
  return EmuSettings::GameViewMode::List;
}

// ---- Sort Column ----
QString sortColumnToString(EmuSettings::SortColumn v) {
  switch (v) {
  case EmuSettings::SortColumn::Name:
    return QStringLiteral("Name");
  case EmuSettings::SortColumn::Serial:
    return QStringLiteral("Serial");
  case EmuSettings::SortColumn::Version:
    return QStringLiteral("Version");
  case EmuSettings::SortColumn::Firmware:
    return QStringLiteral("Firmware");
  case EmuSettings::SortColumn::LastPlayed:
    return QStringLiteral("LastPlayed");
  case EmuSettings::SortColumn::PlayTime:
    return QStringLiteral("PlayTime");
  }
  return QStringLiteral("Name");
}

EmuSettings::SortColumn stringToSortColumn(const QString &s) {
  if (s == QLatin1String("Serial"))
    return EmuSettings::SortColumn::Serial;
  if (s == QLatin1String("Version"))
    return EmuSettings::SortColumn::Version;
  if (s == QLatin1String("Firmware"))
    return EmuSettings::SortColumn::Firmware;
  if (s == QLatin1String("LastPlayed"))
    return EmuSettings::SortColumn::LastPlayed;
  if (s == QLatin1String("PlayTime"))
    return EmuSettings::SortColumn::PlayTime;
  return EmuSettings::SortColumn::Name;
}

// ---- Sort Order ----
QString sortOrderToString(Qt::SortOrder v) {
  return (v == Qt::AscendingOrder) ? QStringLiteral("Ascending")
                                   : QStringLiteral("Descending");
}

Qt::SortOrder stringToSortOrder(const QString &s) {
  return (s == QLatin1String("Descending")) ? Qt::DescendingOrder
                                            : Qt::AscendingOrder;
}

} // anonymous namespace

// ============================================================================
// Singleton
// ============================================================================

EmuSettings &EmuSettings::instance() {
  static EmuSettings inst;
  return inst;
}

EmuSettings::EmuSettings()
    : m_settings(QStringLiteral("RPCS4"), QStringLiteral("RPCS4")) {
  // QSettings uses INI format on all platforms for portability
  m_settings.setFallbacksEnabled(true);
}

// ============================================================================
// Core Paths
// ============================================================================

QString EmuSettings::gameInstallDir() const {
  QMutexLocker locker(&m_mutex);
  return m_settings.value(QStringLiteral("Paths/GameInstallDir"), QString())
      .toString();
}

void EmuSettings::setGameInstallDir(const QString &dir) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("Paths/GameInstallDir"), dir);
}

QString EmuSettings::systemDir() const {
  QMutexLocker locker(&m_mutex);
  return m_settings
      .value(QStringLiteral("Paths/SystemDir"), QStringLiteral("./system"))
      .toString();
}

void EmuSettings::setSystemDir(const QString &dir) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("Paths/SystemDir"), dir);
}

QString EmuSettings::systemExDir() const {
  QMutexLocker locker(&m_mutex);
  return m_settings
      .value(QStringLiteral("Paths/SystemExDir"), QStringLiteral("./system_ex"))
      .toString();
}

void EmuSettings::setSystemExDir(const QString &dir) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("Paths/SystemExDir"), dir);
}

QString EmuSettings::sysmodulesDir() const {
  QMutexLocker locker(&m_mutex);
  return m_settings.value(QStringLiteral("Paths/SysmodulesDir"), QString())
      .toString();
}

void EmuSettings::setSysmodulesDir(const QString &dir) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("Paths/SysmodulesDir"), dir);
}

QString EmuSettings::userDataDir() const {
  return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) +
         QStringLiteral("/RPCS4/");
}

// ============================================================================
// GPU Settings
// ============================================================================

EmuSettings::GpuBackend EmuSettings::gpuBackend() const {
  QMutexLocker locker(&m_mutex);
  return stringToGpuBackend(m_settings
                                .value(QStringLiteral("GPU/Backend"),
                                       gpuBackendToString(GpuBackend::Vulkan))
                                .toString());
}

void EmuSettings::setGpuBackend(GpuBackend backend) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("GPU/Backend"),
                      gpuBackendToString(backend));
}

int EmuSettings::resolutionWidth() const {
  QMutexLocker locker(&m_mutex);
  return m_settings.value(QStringLiteral("GPU/ResolutionWidth"), 1920).toInt();
}

int EmuSettings::resolutionHeight() const {
  QMutexLocker locker(&m_mutex);
  return m_settings.value(QStringLiteral("GPU/ResolutionHeight"), 1080).toInt();
}

void EmuSettings::setResolution(int w, int h) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("GPU/ResolutionWidth"), w);
  m_settings.setValue(QStringLiteral("GPU/ResolutionHeight"), h);
}

float EmuSettings::resolutionScale() const {
  QMutexLocker locker(&m_mutex);
  return m_settings.value(QStringLiteral("GPU/ResolutionScale"), 1.0f)
      .toFloat();
}

void EmuSettings::setResolutionScale(float scale) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("GPU/ResolutionScale"), scale);
}

EmuSettings::AspectRatio EmuSettings::aspectRatio() const {
  QMutexLocker locker(&m_mutex);
  return stringToAspectRatio(m_settings
                                 .value(QStringLiteral("GPU/AspectRatio"),
                                        aspectRatioToString(AspectRatio::_16x9))
                                 .toString());
}

void EmuSettings::setAspectRatio(AspectRatio ratio) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("GPU/AspectRatio"),
                      aspectRatioToString(ratio));
}

EmuSettings::VSyncMode EmuSettings::vSync() const {
  QMutexLocker locker(&m_mutex);
  return stringToVSyncMode(
      m_settings
          .value(QStringLiteral("GPU/VSync"), vSyncModeToString(VSyncMode::On))
          .toString());
}

void EmuSettings::setVSync(VSyncMode mode) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("GPU/VSync"), vSyncModeToString(mode));
}

EmuSettings::ShaderCompilationMode EmuSettings::shaderCompilation() const {
  QMutexLocker locker(&m_mutex);
  return stringToShaderCompilation(
      m_settings
          .value(QStringLiteral("GPU/ShaderCompilation"),
                 shaderCompilationToString(ShaderCompilationMode::Asynchronous))
          .toString());
}

void EmuSettings::setShaderCompilation(ShaderCompilationMode mode) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("GPU/ShaderCompilation"),
                      shaderCompilationToString(mode));
}

bool EmuSettings::shaderCacheEnabled() const {
  QMutexLocker locker(&m_mutex);
  return m_settings.value(QStringLiteral("GPU/ShaderCache"), true).toBool();
}

void EmuSettings::setShaderCacheEnabled(bool enabled) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("GPU/ShaderCache"), enabled);
}

EmuSettings::AntiAliasingMode EmuSettings::antiAliasing() const {
  QMutexLocker locker(&m_mutex);
  return stringToAntiAliasing(
      m_settings
          .value(QStringLiteral("GPU/AntiAliasing"),
                 antiAliasingToString(AntiAliasingMode::Auto))
          .toString());
}

void EmuSettings::setAntiAliasing(AntiAliasingMode mode) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("GPU/AntiAliasing"),
                      antiAliasingToString(mode));
}

EmuSettings::AnisotropicFilteringMode
EmuSettings::anisotropicFiltering() const {
  QMutexLocker locker(&m_mutex);
  return stringToAnisotropicFiltering(
      m_settings
          .value(QStringLiteral("GPU/AnisotropicFiltering"),
                 anisotropicFilteringToString(AnisotropicFilteringMode::Auto))
          .toString());
}

void EmuSettings::setAnisotropicFiltering(AnisotropicFilteringMode mode) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("GPU/AnisotropicFiltering"),
                      anisotropicFilteringToString(mode));
}

bool EmuSettings::fullScreenMode() const {
  QMutexLocker locker(&m_mutex);
  return m_settings.value(QStringLiteral("GPU/FullScreen"), false).toBool();
}

void EmuSettings::setFullScreenMode(bool enabled) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("GPU/FullScreen"), enabled);
}

// ============================================================================
// CPU Settings
// ============================================================================

EmuSettings::CpuBackend EmuSettings::cpuBackend() const {
  QMutexLocker locker(&m_mutex);
  return stringToCpuBackend(m_settings
                                .value(QStringLiteral("CPU/Backend"),
                                       cpuBackendToString(CpuBackend::Native))
                                .toString());
}

void EmuSettings::setCpuBackend(CpuBackend backend) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("CPU/Backend"),
                      cpuBackendToString(backend));
}

EmuSettings::ThreadScheduler EmuSettings::threadScheduler() const {
  QMutexLocker locker(&m_mutex);
  return stringToThreadScheduler(
      m_settings
          .value(QStringLiteral("CPU/ThreadScheduler"),
                 threadSchedulerToString(ThreadScheduler::OS))
          .toString());
}

void EmuSettings::setThreadScheduler(ThreadScheduler scheduler) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("CPU/ThreadScheduler"),
                      threadSchedulerToString(scheduler));
}

bool EmuSettings::enableFastMemory() const {
  QMutexLocker locker(&m_mutex);
  return m_settings.value(QStringLiteral("CPU/FastMemory"), false).toBool();
}

void EmuSettings::setEnableFastMemory(bool enabled) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("CPU/FastMemory"), enabled);
}

bool EmuSettings::enableThreadAffinity() const {
  QMutexLocker locker(&m_mutex);
  return m_settings.value(QStringLiteral("CPU/ThreadAffinity"), false).toBool();
}

void EmuSettings::setEnableThreadAffinity(bool enabled) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("CPU/ThreadAffinity"), enabled);
}

bool EmuSettings::enableUnsafeOptimizations() const {
  QMutexLocker locker(&m_mutex);
  return m_settings.value(QStringLiteral("CPU/UnsafeOptimizations"), false)
      .toBool();
}

void EmuSettings::setEnableUnsafeOptimizations(bool enabled) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("CPU/UnsafeOptimizations"), enabled);
}

// ============================================================================
// Audio Settings
// ============================================================================

EmuSettings::AudioBackend EmuSettings::audioBackend() const {
  QMutexLocker locker(&m_mutex);
  return stringToAudioBackend(
      m_settings
          .value(QStringLiteral("Audio/Backend"),
                 audioBackendToString(AudioBackend::Cubeb))
          .toString());
}

void EmuSettings::setAudioBackend(AudioBackend backend) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("Audio/Backend"),
                      audioBackendToString(backend));
}

int EmuSettings::masterVolume() const {
  QMutexLocker locker(&m_mutex);
  return m_settings.value(QStringLiteral("Audio/MasterVolume"), 100).toInt();
}

void EmuSettings::setMasterVolume(int volume) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("Audio/MasterVolume"),
                      qBound(0, volume, 100));
}

bool EmuSettings::audioEnabled() const {
  QMutexLocker locker(&m_mutex);
  return m_settings.value(QStringLiteral("Audio/Enabled"), true).toBool();
}

void EmuSettings::setAudioEnabled(bool enabled) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("Audio/Enabled"), enabled);
}

int EmuSettings::audioBufferMs() const {
  QMutexLocker locker(&m_mutex);
  return m_settings.value(QStringLiteral("Audio/BufferMs"), 100).toInt();
}

void EmuSettings::setAudioBufferMs(int ms) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("Audio/BufferMs"), qMax(10, ms));
}

QString EmuSettings::audioOutputDevice() const {
  QMutexLocker locker(&m_mutex);
  return m_settings
      .value(QStringLiteral("Audio/OutputDevice"), QStringLiteral("default"))
      .toString();
}

void EmuSettings::setAudioOutputDevice(const QString &device) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("Audio/OutputDevice"), device);
}

// ============================================================================
// System Settings
// ============================================================================

QString EmuSettings::consoleLanguage() const {
  QMutexLocker locker(&m_mutex);
  return m_settings
      .value(QStringLiteral("System/Language"), QStringLiteral("English"))
      .toString();
}

void EmuSettings::setConsoleLanguage(const QString &lang) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("System/Language"), lang);
}

QString EmuSettings::consoleRegion() const {
  QMutexLocker locker(&m_mutex);
  return m_settings
      .value(QStringLiteral("System/Region"), QStringLiteral("Automatic"))
      .toString();
}

void EmuSettings::setConsoleRegion(const QString &region) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("System/Region"), region);
}

int EmuSettings::userId() const {
  QMutexLocker locker(&m_mutex);
  return m_settings.value(QStringLiteral("System/UserId"), 1).toInt();
}

void EmuSettings::setUserId(int id) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("System/UserId"), id);
}

// ============================================================================
// Network Settings
// ============================================================================

bool EmuSettings::enableNetwork() const {
  QMutexLocker locker(&m_mutex);
  return m_settings.value(QStringLiteral("Network/Enabled"), true).toBool();
}

void EmuSettings::setEnableNetwork(bool enabled) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("Network/Enabled"), enabled);
}

// ============================================================================
// Advanced / Debug Settings
// ============================================================================

bool EmuSettings::debugOutput() const {
  QMutexLocker locker(&m_mutex);
  return m_settings.value(QStringLiteral("Advanced/DebugOutput"), false)
      .toBool();
}

void EmuSettings::setDebugOutput(bool enabled) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("Advanced/DebugOutput"), enabled);
}

bool EmuSettings::enableValidationLayers() const {
  QMutexLocker locker(&m_mutex);
  return m_settings.value(QStringLiteral("Advanced/ValidationLayers"), false)
      .toBool();
}

void EmuSettings::setEnableValidationLayers(bool enabled) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("Advanced/ValidationLayers"), enabled);
}

bool EmuSettings::debugGpu() const {
  QMutexLocker locker(&m_mutex);
  return m_settings.value(QStringLiteral("Advanced/DebugGpu"), false).toBool();
}

void EmuSettings::setDebugGpu(bool enabled) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("Advanced/DebugGpu"), enabled);
}

bool EmuSettings::debugCpu() const {
  QMutexLocker locker(&m_mutex);
  return m_settings.value(QStringLiteral("Advanced/DebugCpu"), false).toBool();
}

void EmuSettings::setDebugCpu(bool enabled) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("Advanced/DebugCpu"), enabled);
}

bool EmuSettings::logSpuTranslation() const {
  QMutexLocker locker(&m_mutex);
  return m_settings.value(QStringLiteral("Advanced/LogSpuTranslation"), false)
      .toBool();
}

void EmuSettings::setLogSpuTranslation(bool enabled) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("Advanced/LogSpuTranslation"), enabled);
}

bool EmuSettings::disableCrashHandler() const {
  QMutexLocker locker(&m_mutex);
  return m_settings.value(QStringLiteral("Advanced/DisableCrashHandler"), false)
      .toBool();
}

void EmuSettings::setDisableCrashHandler(bool enabled) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("Advanced/DisableCrashHandler"), enabled);
}

bool EmuSettings::performanceOverlay() const {
  QMutexLocker locker(&m_mutex);
  return m_settings.value(QStringLiteral("Advanced/PerformanceOverlay"), false)
      .toBool();
}

void EmuSettings::setPerformanceOverlay(bool enabled) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("Advanced/PerformanceOverlay"), enabled);
}

bool EmuSettings::experimentalFeatures() const {
  QMutexLocker locker(&m_mutex);
  return m_settings
      .value(QStringLiteral("Advanced/ExperimentalFeatures"), false)
      .toBool();
}

void EmuSettings::setExperimentalFeatures(bool enabled) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("Advanced/ExperimentalFeatures"), enabled);
}

bool EmuSettings::lleSsl() const {
  QMutexLocker locker(&m_mutex);
  return m_settings.value(QStringLiteral("Advanced/LleSsl"), false).toBool();
}

void EmuSettings::setLleSsl(bool enabled) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("Advanced/LleSsl"), enabled);
}

int EmuSettings::gpuDeviceId() const {
  QMutexLocker locker(&m_mutex);
  return m_settings.value(QStringLiteral("Advanced/GpuDeviceId"), 0).toInt();
}

void EmuSettings::setGpuDeviceId(int id) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("Advanced/GpuDeviceId"), id);
}

// ============================================================================
// GPU Hacks
// ============================================================================

bool EmuSettings::copyCommandBuffers() const {
  QMutexLocker locker(&m_mutex);
  return m_settings.value(QStringLiteral("GPUHacks/CopyCommandBuffers"), false)
      .toBool();
}

void EmuSettings::setCopyCommandBuffers(bool enabled) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("GPUHacks/CopyCommandBuffers"), enabled);
}

bool EmuSettings::skipAsyncCompute() const {
  QMutexLocker locker(&m_mutex);
  return m_settings.value(QStringLiteral("GPUHacks/SkipAsyncCompute"), false)
      .toBool();
}

void EmuSettings::setSkipAsyncCompute(bool enabled) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("GPUHacks/SkipAsyncCompute"), enabled);
}

bool EmuSettings::skipWaitRegMem() const {
  QMutexLocker locker(&m_mutex);
  return m_settings.value(QStringLiteral("GPUHacks/SkipWaitRegMem"), false)
      .toBool();
}

void EmuSettings::setSkipWaitRegMem(bool enabled) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("GPUHacks/SkipWaitRegMem"), enabled);
}

bool EmuSettings::disableGnmDetilerTextureSize() const {
  QMutexLocker locker(&m_mutex);
  return m_settings
      .value(QStringLiteral("GPUHacks/DisableGnmDetilerTextureSize"), false)
      .toBool();
}

void EmuSettings::setDisableGnmDetilerTextureSize(bool enabled) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("GPUHacks/DisableGnmDetilerTextureSize"),
                      enabled);
}

bool EmuSettings::disableSgprInitHack() const {
  QMutexLocker locker(&m_mutex);
  return m_settings.value(QStringLiteral("GPUHacks/DisableSgprInitHack"), false)
      .toBool();
}

void EmuSettings::setDisableSgprInitHack(bool enabled) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("GPUHacks/DisableSgprInitHack"), enabled);
}

bool EmuSettings::clampGpuBuffers() const {
  QMutexLocker locker(&m_mutex);
  return m_settings.value(QStringLiteral("GPUHacks/ClampGpuBuffers"), false)
      .toBool();
}

void EmuSettings::setClampGpuBuffers(bool enabled) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("GPUHacks/ClampGpuBuffers"), enabled);
}

bool EmuSettings::skipBindlessBuffers() const {
  QMutexLocker locker(&m_mutex);
  return m_settings.value(QStringLiteral("GPUHacks/SkipBindlessBuffers"), false)
      .toBool();
}

void EmuSettings::setSkipBindlessBuffers(bool enabled) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("GPUHacks/SkipBindlessBuffers"), enabled);
}

bool EmuSettings::forceInitSceCompositor() const {
  QMutexLocker locker(&m_mutex);
  return m_settings
      .value(QStringLiteral("GPUHacks/ForceInitSceCompositor"), false)
      .toBool();
}

void EmuSettings::setForceInitSceCompositor(bool enabled) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("GPUHacks/ForceInitSceCompositor"),
                      enabled);
}

// ============================================================================
// UI Settings
// ============================================================================

EmuSettings::GameViewMode EmuSettings::gameViewMode() const {
  QMutexLocker locker(&m_mutex);
  return stringToGameViewMode(
      m_settings
          .value(QStringLiteral("UI/ViewMode"),
                 gameViewModeToString(GameViewMode::List))
          .toString());
}

void EmuSettings::setGameViewMode(GameViewMode mode) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("UI/ViewMode"),
                      gameViewModeToString(mode));
}

EmuSettings::SortColumn EmuSettings::sortColumn() const {
  QMutexLocker locker(&m_mutex);
  return stringToSortColumn(m_settings
                                .value(QStringLiteral("UI/SortColumn"),
                                       sortColumnToString(SortColumn::Name))
                                .toString());
}

void EmuSettings::setSortColumn(SortColumn column) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("UI/SortColumn"),
                      sortColumnToString(column));
}

Qt::SortOrder EmuSettings::sortOrder() const {
  QMutexLocker locker(&m_mutex);
  return stringToSortOrder(m_settings
                               .value(QStringLiteral("UI/SortOrder"),
                                      sortOrderToString(Qt::AscendingOrder))
                               .toString());
}

void EmuSettings::setSortOrder(Qt::SortOrder order) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("UI/SortOrder"), sortOrderToString(order));
}

bool EmuSettings::showHiddenGames() const {
  QMutexLocker locker(&m_mutex);
  return m_settings.value(QStringLiteral("UI/ShowHiddenGames"), false).toBool();
}

void EmuSettings::setShowHiddenGames(bool show) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("UI/ShowHiddenGames"), show);
}

bool EmuSettings::showToolbar() const {
  QMutexLocker locker(&m_mutex);
  return m_settings.value(QStringLiteral("UI/ShowToolbar"), true).toBool();
}

void EmuSettings::setShowToolbar(bool show) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("UI/ShowToolbar"), show);
}

bool EmuSettings::showStatusBar() const {
  QMutexLocker locker(&m_mutex);
  return m_settings.value(QStringLiteral("UI/ShowStatusBar"), true).toBool();
}

void EmuSettings::setShowStatusBar(bool show) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("UI/ShowStatusBar"), show);
}

QString EmuSettings::uiLanguage() const {
  QMutexLocker locker(&m_mutex);
  return m_settings.value(QStringLiteral("UI/Language"),
                          QStringLiteral("en")).toString();
}

void EmuSettings::setUiLanguage(const QString &language) {
  QMutexLocker locker(&m_mutex);
  const QString normalized =
      language.compare(QStringLiteral("ar"), Qt::CaseInsensitive) == 0
          ? QStringLiteral("ar")
          : QStringLiteral("en");
  m_settings.setValue(QStringLiteral("UI/Language"), normalized);
}

QString EmuSettings::windowGeometry() const {
  QMutexLocker locker(&m_mutex);
  return m_settings.value(QStringLiteral("UI/WindowGeometry"), QString())
      .toString();
}

void EmuSettings::setWindowGeometry(const QString &geometry) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("UI/WindowGeometry"), geometry);
}

// ============================================================================
// Firmware Info
// ============================================================================

QString EmuSettings::firmwareVersion() const {
  QMutexLocker locker(&m_mutex);
  return m_settings.value(QStringLiteral("Firmware/Version"), QString())
      .toString();
}

void EmuSettings::setFirmwareVersion(const QString &version) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("Firmware/Version"), version);
}

bool EmuSettings::firmwareInstalled() const {
  QMutexLocker locker(&m_mutex);
  return m_settings.value(QStringLiteral("Firmware/Installed"), false).toBool();
}

void EmuSettings::setFirmwareInstalled(bool installed) {
  QMutexLocker locker(&m_mutex);
  m_settings.setValue(QStringLiteral("Firmware/Installed"), installed);
}

// ============================================================================
// Persistence
// ============================================================================

void EmuSettings::load() {
  QMutexLocker locker(&m_mutex);
  m_settings.sync();
}

void EmuSettings::save() {
  QMutexLocker locker(&m_mutex);
  m_settings.sync();
}