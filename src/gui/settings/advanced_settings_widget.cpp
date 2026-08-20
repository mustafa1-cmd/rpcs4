// SPDX-FileCopyrightText: 2024 RPCS4 Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "gui/settings/advanced_settings_widget.hpp"
#include "util/config.hpp"

#include <QVBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QCheckBox>
#include <QSpinBox>
#include <QLabel>
#include <QScrollArea>

AdvancedSettingsWidget::AdvancedSettingsWidget(QWidget* parent)
    : QWidget(parent) {
    setupUi();
}

QCheckBox* AdvancedSettingsWidget::addCheckBox(QGroupBox* group,
                                                  const QString& text,
                                                  const QString& tooltip,
                                                  const QString& objectName) {
    auto* form = qobject_cast<QFormLayout*>(group->layout());
    auto* check = new QCheckBox(text);
    check->setObjectName(objectName);
    check->setToolTip(tooltip);
    form->addRow(check);
    return check;
}

void AdvancedSettingsWidget::setupUi() {
    auto* scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setObjectName("advancedSettingsScroll");

    auto* scrollContent = new QWidget();
    auto* mainLayout = new QVBoxLayout(scrollContent);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(12);

    // Page title
    auto* titleLabel = new QLabel(tr("Advanced Configuration"));
    titleLabel->setObjectName("settingsPageTitle");
    titleLabel->setStyleSheet(
        "QLabel#settingsPageTitle {"
        "  font-size: 18px;"
        "  font-weight: bold;"
        "  color: #e94560;"
        "  padding-bottom: 6px;"
        "}");
    mainLayout->addWidget(titleLabel);

    // Warning label
    auto* warningLabel = new QLabel(
        tr("⚠ These settings are for developers and advanced users only.\n"
           "Changing these may cause instability."));
    warningLabel->setObjectName("advancedWarningLabel");
    warningLabel->setWordWrap(true);
    warningLabel->setStyleSheet(
        "QLabel#advancedWarningLabel {"
        "  background-color: #3d2b00;"
        "  color: #f0ad4e;"
        "  border: 1px solid #f0ad4e;"
        "  border-radius: 5px;"
        "  padding: 10px;"
        "  font-weight: bold;"
        "}");
    mainLayout->addWidget(warningLabel);

    // --- Debug Group ---
    auto* debugGroup = new QGroupBox(tr("Debug"));
    debugGroup->setObjectName("advancedDebugGroup");
    auto* debugForm = new QFormLayout(debugGroup);
    debugForm->setContentsMargins(10, 18, 10, 10);
    debugForm->setSpacing(10);
    debugForm->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);

    m_debugOutputCheck = new QCheckBox(tr("Enable Debug Output"));
    m_debugOutputCheck->setObjectName("debugOutputCheck");
    m_debugOutputCheck->setToolTip(
        tr("Enable verbose debug logging to the log window."));
    debugForm->addRow(m_debugOutputCheck);

    m_validationLayersCheck = new QCheckBox(tr("Enable Validation Layers"));
    m_validationLayersCheck->setObjectName("validationLayersCheck");
    m_validationLayersCheck->setToolTip(
        tr("Enable Vulkan validation layers for debugging GPU issues.\n"
           "Significantly reduces performance."));
    debugForm->addRow(m_validationLayersCheck);

    m_debugGpuCheck = new QCheckBox(tr("Debug GPU"));
    m_debugGpuCheck->setObjectName("debugGpuCheck");
    m_debugGpuCheck->setToolTip(
        tr("Enable GPU debugging. Logs detailed GPU command information."));
    debugForm->addRow(m_debugGpuCheck);

    m_debugCpuCheck = new QCheckBox(tr("Debug CPU"));
    m_debugCpuCheck->setObjectName("debugCpuCheck");
    m_debugCpuCheck->setToolTip(
        tr("Enable CPU debugging. Logs detailed CPU execution information."));
    debugForm->addRow(m_debugCpuCheck);

    m_logSpuTranslationCheck = new QCheckBox(tr("Log SPU Translation"));
    m_logSpuTranslationCheck->setObjectName("logSpuTranslationCheck");
    m_logSpuTranslationCheck->setToolTip(
        tr("Log SPU (Synergistic Processing Unit) shader translation details."));
    debugForm->addRow(m_logSpuTranslationCheck);

    m_disableCrashHandlerCheck = new QCheckBox(tr("Disable Crash Handler"));
    m_disableCrashHandlerCheck->setObjectName("disableCrashHandlerCheck");
    m_disableCrashHandlerCheck->setToolTip(
        tr("Disable the built-in crash handler.\n"
           "Useful for debugging with an external debugger (GDB, LLDB)."));
    debugForm->addRow(m_disableCrashHandlerCheck);

    mainLayout->addWidget(debugGroup);

    // --- Performance Group ---
    auto* perfGroup = new QGroupBox(tr("Performance"));
    perfGroup->setObjectName("advancedPerfGroup");
    auto* perfForm = new QFormLayout(perfGroup);
    perfForm->setContentsMargins(10, 18, 10, 10);
    perfForm->setSpacing(10);
    perfForm->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);

    m_performanceOverlayCheck = new QCheckBox(tr("Enable Performance Overlay"));
    m_performanceOverlayCheck->setObjectName("performanceOverlayCheck");
    m_performanceOverlayCheck->setToolTip(
        tr("Show an on-screen overlay with FPS, frame time, and resource usage."));
    perfForm->addRow(m_performanceOverlayCheck);

    m_experimentalFeaturesCheck = new QCheckBox(tr("Enable Experimental Features"));
    m_experimentalFeaturesCheck->setObjectName("experimentalFeaturesCheck");
    m_experimentalFeaturesCheck->setToolTip(
        tr("Enable experimental features that are still in development.\n"
           "May cause crashes or incorrect behavior."));
    perfForm->addRow(m_experimentalFeaturesCheck);

    mainLayout->addWidget(perfGroup);

    // --- Emulation Group ---
    auto* emuGroup = new QGroupBox(tr("Emulation"));
    emuGroup->setObjectName("advancedEmuGroup");
    auto* emuForm = new QFormLayout(emuGroup);
    emuForm->setContentsMargins(10, 18, 10, 10);
    emuForm->setSpacing(10);
    emuForm->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);

    m_lleSslCheck = new QCheckBox(tr("Enable LLE SSL"));
    m_lleSslCheck->setObjectName("lleSslCheck");
    m_lleSslCheck->setToolTip(
        tr("Use Low-Level Emulation for SSL/TLS.\n"
           "Intercepts SSL calls to allow network traffic inspection.\n"
           "Required for some network features."));
    emuForm->addRow(m_lleSslCheck);

    mainLayout->addWidget(emuGroup);

    // --- GPU Hacks Group ---
    auto* hacksGroup = new QGroupBox(tr("GPU Hacks"));
    hacksGroup->setObjectName("advancedGpuHacksGroup");
    auto* hacksForm = new QFormLayout(hacksGroup);
    hacksForm->setContentsMargins(10, 18, 10, 10);
    hacksForm->setSpacing(10);
    hacksForm->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);

    m_copyCommandBuffersCheck = new QCheckBox(tr("Copy Command Buffers"));
    m_copyCommandBuffersCheck->setObjectName("copyCommandBuffersCheck");
    m_copyCommandBuffersCheck->setToolTip(
        tr("Create a copy of GPU command buffers before processing.\n"
           "Can fix some rendering issues at the cost of memory."));
    hacksForm->addRow(m_copyCommandBuffersCheck);

    m_skipAsyncComputeCheck = new QCheckBox(tr("Skip Async Compute Dispatches"));
    m_skipAsyncComputeCheck->setObjectName("skipAsyncComputeCheck");
    m_skipAsyncComputeCheck->setToolTip(
        tr("Skip asynchronous compute dispatches.\n"
           "May fix some rendering artifacts in certain games."));
    hacksForm->addRow(m_skipAsyncComputeCheck);

    m_skipWaitRegMemCheck = new QCheckBox(tr("Skip WaitRegMem"));
    m_skipWaitRegMemCheck->setObjectName("skipWaitRegMemCheck");
    m_skipWaitRegMemCheck->setToolTip(
        tr("Skip GPU register memory wait operations.\n"
           "Can improve performance but may cause visual glitches."));
    hacksForm->addRow(m_skipWaitRegMemCheck);

    m_disableGnmDetilerTextureSizeCheck = new QCheckBox(tr("Disable GNM Detiler Texture Size"));
    m_disableGnmDetilerTextureSizeCheck->setObjectName("disableGnmDetilerTextureSizeCheck");
    m_disableGnmDetilerTextureSizeCheck->setToolTip(
        tr("Disable the GNM detiler texture size override.\n"
           "May help with games that have incorrect texture dimensions."));
    hacksForm->addRow(m_disableGnmDetilerTextureSizeCheck);

    m_disableSgprInitHackCheck = new QCheckBox(tr("Disable SGPR Init Hack"));
    m_disableSgprInitHackCheck->setObjectName("disableSgprInitHackCheck");
    m_disableSgprInitHackCheck->setToolTip(
        tr("Disable the SGPR (Scalar General Purpose Register) initialization hack.\n"
           "Some games rely on uninitialized register values."));
    hacksForm->addRow(m_disableSgprInitHackCheck);

    m_clampGpuBuffersCheck = new QCheckBox(tr("Clamp GPU Buffers"));
    m_clampGpuBuffersCheck->setObjectName("clampGpuBuffersCheck");
    m_clampGpuBuffersCheck->setToolTip(
        tr("Clamp GPU buffer addresses to valid memory ranges.\n"
           "Can prevent crashes from out-of-bounds buffer access."));
    hacksForm->addRow(m_clampGpuBuffersCheck);

    m_skipBindlessBuffersCheck = new QCheckBox(tr("Skip Bindless Buffers"));
    m_skipBindlessBuffersCheck->setObjectName("skipBindlessBuffersCheck");
    m_skipBindlessBuffersCheck->setToolTip(
        tr("Skip bindless buffer descriptors.\n"
           "Can fix certain rendering issues in games using bindless resources."));
    hacksForm->addRow(m_skipBindlessBuffersCheck);

    m_forceInitSceCompositorCheck = new QCheckBox(tr("Force Init SceCompositor"));
    m_forceInitSceCompositorCheck->setObjectName("forceInitSceCompositorCheck");
    m_forceInitSceCompositorCheck->setToolTip(
        tr("Force initialization of the SceCompositor system module.\n"
           "May fix display issues in games that don't properly initialize it."));
    hacksForm->addRow(m_forceInitSceCompositorCheck);

    mainLayout->addWidget(hacksGroup);

    // --- GPU Device Group ---
    auto* gpuDeviceGroup = new QGroupBox(tr("GPU Device"));
    gpuDeviceGroup->setObjectName("advancedGpuDeviceGroup");
    auto* gpuDeviceForm = new QFormLayout(gpuDeviceGroup);
    gpuDeviceForm->setContentsMargins(10, 18, 10, 10);
    gpuDeviceForm->setSpacing(10);
    gpuDeviceForm->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);

    m_gpuDeviceIdSpin = new QSpinBox();
    m_gpuDeviceIdSpin->setObjectName("gpuDeviceIdSpin");
    m_gpuDeviceIdSpin->setRange(0, 99);
    m_gpuDeviceIdSpin->setToolTip(
        tr("Select which GPU device to use (by index).\n"
           "0 = Default/First GPU.\n"
           "Change if you have multiple GPUs and want to use a specific one."));
    gpuDeviceForm->addRow(tr("GPU Device ID:"), m_gpuDeviceIdSpin);

    mainLayout->addWidget(gpuDeviceGroup);

    mainLayout->addStretch();

    scrollArea->setWidget(scrollContent);

    auto* outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(0, 0, 0, 0);
    outerLayout->addWidget(scrollArea);
}

void AdvancedSettingsWidget::loadSettings() {
    auto& settings = EmuSettings::instance();

    // Debug
    m_debugOutputCheck->setChecked(settings.debugOutput());
    m_validationLayersCheck->setChecked(settings.enableValidationLayers());
    m_debugGpuCheck->setChecked(settings.debugGpu());
    m_debugCpuCheck->setChecked(settings.debugCpu());
    m_logSpuTranslationCheck->setChecked(settings.logSpuTranslation());
    m_disableCrashHandlerCheck->setChecked(settings.disableCrashHandler());

    // Performance
    m_performanceOverlayCheck->setChecked(settings.performanceOverlay());
    m_experimentalFeaturesCheck->setChecked(settings.experimentalFeatures());

    // Emulation
    m_lleSslCheck->setChecked(settings.lleSsl());

    // GPU Hacks
    m_copyCommandBuffersCheck->setChecked(settings.copyCommandBuffers());
    m_skipAsyncComputeCheck->setChecked(settings.skipAsyncCompute());
    m_skipWaitRegMemCheck->setChecked(settings.skipWaitRegMem());
    m_disableGnmDetilerTextureSizeCheck->setChecked(settings.disableGnmDetilerTextureSize());
    m_disableSgprInitHackCheck->setChecked(settings.disableSgprInitHack());
    m_clampGpuBuffersCheck->setChecked(settings.clampGpuBuffers());
    m_skipBindlessBuffersCheck->setChecked(settings.skipBindlessBuffers());
    m_forceInitSceCompositorCheck->setChecked(settings.forceInitSceCompositor());

    // GPU Device
    m_gpuDeviceIdSpin->setValue(settings.gpuDeviceId());
}

void AdvancedSettingsWidget::saveSettings() {
    auto& settings = EmuSettings::instance();

    // Debug
    settings.setDebugOutput(m_debugOutputCheck->isChecked());
    settings.setEnableValidationLayers(m_validationLayersCheck->isChecked());
    settings.setDebugGpu(m_debugGpuCheck->isChecked());
    settings.setDebugCpu(m_debugCpuCheck->isChecked());
    settings.setLogSpuTranslation(m_logSpuTranslationCheck->isChecked());
    settings.setDisableCrashHandler(m_disableCrashHandlerCheck->isChecked());

    // Performance
    settings.setPerformanceOverlay(m_performanceOverlayCheck->isChecked());
    settings.setExperimentalFeatures(m_experimentalFeaturesCheck->isChecked());

    // Emulation
    settings.setLleSsl(m_lleSslCheck->isChecked());

    // GPU Hacks
    settings.setCopyCommandBuffers(m_copyCommandBuffersCheck->isChecked());
    settings.setSkipAsyncCompute(m_skipAsyncComputeCheck->isChecked());
    settings.setSkipWaitRegMem(m_skipWaitRegMemCheck->isChecked());
    settings.setDisableGnmDetilerTextureSize(m_disableGnmDetilerTextureSizeCheck->isChecked());
    settings.setDisableSgprInitHack(m_disableSgprInitHackCheck->isChecked());
    settings.setClampGpuBuffers(m_clampGpuBuffersCheck->isChecked());
    settings.setSkipBindlessBuffers(m_skipBindlessBuffersCheck->isChecked());
    settings.setForceInitSceCompositor(m_forceInitSceCompositorCheck->isChecked());

    // GPU Device
    settings.setGpuDeviceId(m_gpuDeviceIdSpin->value());
}
