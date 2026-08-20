// SPDX-FileCopyrightText: 2024 RPCS4 Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "gui/settings/gpu_settings_widget.hpp"
#include "util/config.hpp"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QComboBox>
#include <QCheckBox>
#include <QLabel>
#include <QScrollArea>

GpuSettingsWidget::GpuSettingsWidget(QWidget* parent)
    : QWidget(parent) {
    setupUi();
}

void GpuSettingsWidget::setupUi() {
    auto* scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setObjectName("gpuSettingsScroll");

    auto* scrollContent = new QWidget();
    auto* mainLayout = new QVBoxLayout(scrollContent);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(12);

    // Page title
    auto* titleLabel = new QLabel(tr("Graphics Configuration"));
    titleLabel->setObjectName("settingsPageTitle");
    titleLabel->setStyleSheet(
        "QLabel#settingsPageTitle {"
        "  font-size: 18px;"
        "  font-weight: bold;"
        "  color: #e94560;"
        "  padding-bottom: 6px;"
        "}");
    mainLayout->addWidget(titleLabel);

    // --- Rendering Group ---
    auto* renderingGroup = new QGroupBox(tr("Rendering"));
    renderingGroup->setObjectName("gpuRenderingGroup");
    auto* renderingForm = new QFormLayout(renderingGroup);
    renderingForm->setContentsMargins(10, 18, 10, 10);
    renderingForm->setSpacing(10);
    renderingForm->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);

    // Renderer
    m_rendererCombo = new QComboBox();
    m_rendererCombo->setObjectName("rendererCombo");
    m_rendererCombo->addItem(tr("Vulkan"), static_cast<int>(EmuSettings::Renderer::Vulkan));
    m_rendererCombo->setToolTip(
        tr("Select the graphics renderer backend.\n"
           "Vulkan is the only supported backend and provides the best performance."));
    renderingForm->addRow(tr("Renderer:"), m_rendererCombo);

    // Resolution
    m_resolutionCombo = new QComboBox();
    m_resolutionCombo->setObjectName("resolutionCombo");
    m_resolutionPresets = {
        {1280, 720},
        {1920, 1080},
        {2560, 1440},
        {3840, 2160},
    };
    for (const auto& preset : m_resolutionPresets) {
        m_resolutionCombo->addItem(
            tr("%1 x %2").arg(preset.width).arg(preset.height),
            QSize(preset.width, preset.height));
    }
    m_resolutionCombo->setToolTip(
        tr("Set the output resolution.\n"
           "Higher resolutions require more GPU power."));
    renderingForm->addRow(tr("Resolution:"), m_resolutionCombo);

    // Resolution Scale
    m_resolutionScaleCombo = new QComboBox();
    m_resolutionScaleCombo->setObjectName("resolutionScaleCombo");
    m_resolutionScaleCombo->addItem(tr("50%"), 0.5f);
    m_resolutionScaleCombo->addItem(tr("75%"), 0.75f);
    m_resolutionScaleCombo->addItem(tr("100% (Native)"), 1.0f);
    m_resolutionScaleCombo->addItem(tr("150%"), 1.5f);
    m_resolutionScaleCombo->addItem(tr("200%"), 2.0f);
    m_resolutionScaleCombo->addItem(tr("300%"), 3.0f);
    m_resolutionScaleCombo->addItem(tr("400%"), 4.0f);
    m_resolutionScaleCombo->setToolTip(
        tr("Scale the internal render resolution.\n"
           "100% renders at native PS4 resolution.\n"
           "Higher values improve image quality at the cost of performance."));
    renderingForm->addRow(tr("Resolution Scale:"), m_resolutionScaleCombo);

    // Aspect Ratio
    m_aspectRatioCombo = new QComboBox();
    m_aspectRatioCombo->setObjectName("aspectRatioCombo");
    m_aspectRatioCombo->addItem(tr("Automatic"), static_cast<int>(EmuSettings::AspectRatio::Automatic));
    m_aspectRatioCombo->addItem(tr("16:9"), static_cast<int>(EmuSettings::AspectRatio::_16x9));
    m_aspectRatioCombo->addItem(tr("4:3"), static_cast<int>(EmuSettings::AspectRatio::_4x3));
    m_aspectRatioCombo->setToolTip(
        tr("Set the display aspect ratio.\n"
           "Automatic: Use the game's native aspect ratio.\n"
           "16:9: Force widescreen.\n"
           "4:3: Force standard definition."));
    renderingForm->addRow(tr("Aspect Ratio:"), m_aspectRatioCombo);

    mainLayout->addWidget(renderingGroup);

    // --- Display Group ---
    auto* displayGroup = new QGroupBox(tr("Display"));
    displayGroup->setObjectName("gpuDisplayGroup");
    auto* displayForm = new QFormLayout(displayGroup);
    displayForm->setContentsMargins(10, 18, 10, 10);
    displayForm->setSpacing(10);
    displayForm->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);

    m_vsyncCheck = new QCheckBox(tr("Enable VSync"));
    m_vsyncCheck->setObjectName("vsyncCheck");
    m_vsyncCheck->setToolTip(
        tr("Enable vertical synchronization to prevent screen tearing.\n"
           "May introduce input lag and reduce FPS."));
    displayForm->addRow(m_vsyncCheck);

    m_vsyncModeCombo = new QComboBox();
    m_vsyncModeCombo->setObjectName("vsyncModeCombo");
    m_vsyncModeCombo->addItem(tr("Off"), static_cast<int>(EmuSettings::VSyncMode::Off));
    m_vsyncModeCombo->addItem(tr("On"), static_cast<int>(EmuSettings::VSyncMode::On));
    m_vsyncModeCombo->addItem(tr("Mailbox"), static_cast<int>(EmuSettings::VSyncMode::Mailbox));
    m_vsyncModeCombo->setToolTip(
        tr("VSync mode selection.\n"
           "Off: No synchronization (may tear).\n"
           "On: Standard vsync (caps FPS to monitor refresh rate).\n"
           "Mailbox: Low-latency vsync without stuttering."));
    displayForm->addRow(tr("VSync Mode:"), m_vsyncModeCombo);

    m_fullScreenCheck = new QCheckBox(tr("Full Screen Mode"));
    m_fullScreenCheck->setObjectName("fullScreenCheck");
    m_fullScreenCheck->setToolTip(
        tr("Start games in full screen mode.\n"
           "You can toggle full screen at runtime with Alt+Enter."));
    displayForm->addRow(m_fullScreenCheck);

    mainLayout->addWidget(displayGroup);

    // --- Shaders & Anti-Aliasing Group ---
    auto* shaderAaGroup = new QGroupBox(tr("Shaders & Anti-Aliasing"));
    shaderAaGroup->setObjectName("gpuShaderAaGroup");
    auto* shaderAaForm = new QFormLayout(shaderAaGroup);
    shaderAaForm->setContentsMargins(10, 18, 10, 10);
    shaderAaForm->setSpacing(10);
    shaderAaForm->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);

    // Shader Compilation
    m_shaderCompilationCombo = new QComboBox();
    m_shaderCompilationCombo->setObjectName("shaderCompilationCombo");
    m_shaderCompilationCombo->addItem(tr("Asynchronous"),
        static_cast<int>(EmuSettings::ShaderCompilationMode::Asynchronous));
    m_shaderCompilationCombo->addItem(tr("Synchronous"),
        static_cast<int>(EmuSettings::ShaderCompilationMode::Synchronous));
    m_shaderCompilationCombo->addItem(tr("Async + Skip"),
        static_cast<int>(EmuSettings::ShaderCompilationMode::AsyncWithSkip));
    m_shaderCompilationCombo->setToolTip(
        tr("Shader compilation mode.\n"
           "Asynchronous: Compile shaders in the background (recommended).\n"
           "Synchronous: Wait for shader compilation (more stutter).\n"
           "Async + Skip: Skip uncompiled shaders (less stutter, visual glitches)."));
    shaderAaForm->addRow(tr("Shader Compilation:"), m_shaderCompilationCombo);

    m_shaderCacheCheck = new QCheckBox(tr("Enable Shader Cache"));
    m_shaderCacheCheck->setObjectName("shaderCacheCheck");
    m_shaderCacheCheck->setToolTip(
        tr("Cache compiled shaders to disk. Reduces stuttering on subsequent game runs."));
    shaderAaForm->addRow(m_shaderCacheCheck);

    // Anti-Aliasing
    m_antiAliasingCombo = new QComboBox();
    m_antiAliasingCombo->setObjectName("antiAliasingCombo");
    m_antiAliasingCombo->addItem(tr("Auto"), static_cast<int>(EmuSettings::AntiAliasingMode::Auto));
    m_antiAliasingCombo->addItem(tr("None"), static_cast<int>(EmuSettings::AntiAliasingMode::None));
    m_antiAliasingCombo->addItem(tr("FXAA"), static_cast<int>(EmuSettings::AntiAliasingMode::FXAA));
    m_antiAliasingCombo->addItem(tr("MSAA 2x"), static_cast<int>(EmuSettings::AntiAliasingMode::MSAA_2x));
    m_antiAliasingCombo->addItem(tr("MSAA 4x"), static_cast<int>(EmuSettings::AntiAliasingMode::MSAA_4x));
    m_antiAliasingCombo->addItem(tr("MSAA 8x"), static_cast<int>(EmuSettings::AntiAliasingMode::MSAA_8x));
    m_antiAliasingCombo->setToolTip(
        tr("Anti-aliasing mode.\n"
           "Auto: Let the game decide.\n"
           "None: Disable anti-aliasing (best performance).\n"
           "FXAA: Fast post-process anti-aliasing.\n"
           "MSAA: Multi-sample anti-aliasing (higher quality, more GPU cost)."));
    shaderAaForm->addRow(tr("Anti-Aliasing:"), m_antiAliasingCombo);

    // Anisotropic Filtering
    m_anisotropicCombo = new QComboBox();
    m_anisotropicCombo->setObjectName("anisotropicCombo");
    m_anisotropicCombo->addItem(tr("Auto"), static_cast<int>(EmuSettings::AnisotropicFilteringMode::Auto));
    m_anisotropicCombo->addItem(tr("None"), static_cast<int>(EmuSettings::AnisotropicFilteringMode::None));
    m_anisotropicCombo->addItem(tr("2x"), static_cast<int>(EmuSettings::AnisotropicFilteringMode::x2));
    m_anisotropicCombo->addItem(tr("4x"), static_cast<int>(EmuSettings::AnisotropicFilteringMode::x4));
    m_anisotropicCombo->addItem(tr("8x"), static_cast<int>(EmuSettings::AnisotropicFilteringMode::x8));
    m_anisotropicCombo->addItem(tr("16x"), static_cast<int>(EmuSettings::AnisotropicFilteringMode::x16));
    m_anisotropicCombo->setToolTip(
        tr("Anisotropic filtering level.\n"
           "Improves texture quality at oblique angles.\n"
           "Auto: Let the game decide.\n"
           "Higher values improve quality at a small GPU cost."));
    shaderAaForm->addRow(tr("Anisotropic Filtering:"), m_anisotropicCombo);

    mainLayout->addWidget(shaderAaGroup);

    mainLayout->addStretch();

    scrollArea->setWidget(scrollContent);

    auto* outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(0, 0, 0, 0);
    outerLayout->addWidget(scrollArea);
}

void GpuSettingsWidget::loadSettings() {
    auto& settings = EmuSettings::instance();

    // Renderer
    const auto renderer = settings.gpuBackend(); // Use GPU backend for renderer selection
    for (int i = 0; i < m_rendererCombo->count(); ++i) {
        if (m_rendererCombo->itemData(i).toInt() == static_cast<int>(EmuSettings::Renderer::Vulkan)) {
            m_rendererCombo->setCurrentIndex(i);
            break;
        }
    }

    // Resolution
    const int resW = settings.resolutionWidth();
    const int resH = settings.resolutionHeight();
    for (int i = 0; i < m_resolutionCombo->count(); ++i) {
        auto size = m_resolutionCombo->itemData(i).toSize();
        if (size.width() == resW && size.height() == resH) {
            m_resolutionCombo->setCurrentIndex(i);
            break;
        }
    }

    // Resolution Scale
    const float scale = settings.resolutionScale();
    for (int i = 0; i < m_resolutionScaleCombo->count(); ++i) {
        if (qFuzzyCompare(m_resolutionScaleCombo->itemData(i).toFloat(), scale)) {
            m_resolutionScaleCombo->setCurrentIndex(i);
            break;
        }
    }

    // Aspect Ratio
    const auto aspect = settings.aspectRatio();
    for (int i = 0; i < m_aspectRatioCombo->count(); ++i) {
        if (m_aspectRatioCombo->itemData(i).toInt() == static_cast<int>(aspect)) {
            m_aspectRatioCombo->setCurrentIndex(i);
            break;
        }
    }

    // VSync
    const auto vsync = settings.vSync();
    for (int i = 0; i < m_vsyncModeCombo->count(); ++i) {
        if (m_vsyncModeCombo->itemData(i).toInt() == static_cast<int>(vsync)) {
            m_vsyncModeCombo->setCurrentIndex(i);
            break;
        }
    }
    m_vsyncCheck->setChecked(vsync != EmuSettings::VSyncMode::Off);

    m_fullScreenCheck->setChecked(settings.fullScreenMode());

    // Shader Compilation
    const auto shaderMode = settings.shaderCompilation();
    for (int i = 0; i < m_shaderCompilationCombo->count(); ++i) {
        if (m_shaderCompilationCombo->itemData(i).toInt() == static_cast<int>(shaderMode)) {
            m_shaderCompilationCombo->setCurrentIndex(i);
            break;
        }
    }

    m_shaderCacheCheck->setChecked(settings.shaderCacheEnabled());

    // Anti-Aliasing
    const auto aa = settings.antiAliasing();
    for (int i = 0; i < m_antiAliasingCombo->count(); ++i) {
        if (m_antiAliasingCombo->itemData(i).toInt() == static_cast<int>(aa)) {
            m_antiAliasingCombo->setCurrentIndex(i);
            break;
        }
    }

    // Anisotropic Filtering
    const auto af = settings.anisotropicFiltering();
    for (int i = 0; i < m_anisotropicCombo->count(); ++i) {
        if (m_anisotropicCombo->itemData(i).toInt() == static_cast<int>(af)) {
            m_anisotropicCombo->setCurrentIndex(i);
            break;
        }
    }
}

void GpuSettingsWidget::saveSettings() {
    auto& settings = EmuSettings::instance();

    // Resolution
    auto resSize = m_resolutionCombo->currentData().toSize();
    settings.setResolution(resSize.width(), resSize.height());

    // Resolution Scale
    settings.setResolutionScale(m_resolutionScaleCombo->currentData().toFloat());

    // Aspect Ratio
    settings.setAspectRatio(static_cast<EmuSettings::AspectRatio>(
        m_aspectRatioCombo->currentData().toInt()));

    // VSync
    if (m_vsyncCheck->isChecked()) {
        settings.setVSync(static_cast<EmuSettings::VSyncMode>(
            m_vsyncModeCombo->currentData().toInt()));
    } else {
        settings.setVSync(EmuSettings::VSyncMode::Off);
    }

    settings.setFullScreenMode(m_fullScreenCheck->isChecked());

    // Shader Compilation
    settings.setShaderCompilation(static_cast<EmuSettings::ShaderCompilationMode>(
        m_shaderCompilationCombo->currentData().toInt()));

    settings.setShaderCacheEnabled(m_shaderCacheCheck->isChecked());

    // Anti-Aliasing
    settings.setAntiAliasing(static_cast<EmuSettings::AntiAliasingMode>(
        m_antiAliasingCombo->currentData().toInt()));

    // Anisotropic Filtering
    settings.setAnisotropicFiltering(static_cast<EmuSettings::AnisotropicFilteringMode>(
        m_anisotropicCombo->currentData().toInt()));
}
