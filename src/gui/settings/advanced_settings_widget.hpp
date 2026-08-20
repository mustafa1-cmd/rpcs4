// SPDX-FileCopyrightText: 2024 RPCS4 Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QWidget>

class QCheckBox;
class QSpinBox;
class QLabel;

class AdvancedSettingsWidget : public QWidget {
    Q_OBJECT

public:
    explicit AdvancedSettingsWidget(QWidget* parent = nullptr);

    void loadSettings();
    void saveSettings();

private:
    void setupUi();
    QCheckBox* addCheckBox(QGroupBox* group, const QString& text, const QString& tooltip, const QString& objectName);

    // Debug
    QCheckBox* m_debugOutputCheck = nullptr;
    QCheckBox* m_validationLayersCheck = nullptr;
    QCheckBox* m_debugGpuCheck = nullptr;
    QCheckBox* m_debugCpuCheck = nullptr;
    QCheckBox* m_logSpuTranslationCheck = nullptr;
    QCheckBox* m_disableCrashHandlerCheck = nullptr;

    // Performance
    QCheckBox* m_performanceOverlayCheck = nullptr;
    QCheckBox* m_experimentalFeaturesCheck = nullptr;

    // Emulation
    QCheckBox* m_lleSslCheck = nullptr;

    // GPU Hacks
    QCheckBox* m_copyCommandBuffersCheck = nullptr;
    QCheckBox* m_skipAsyncComputeCheck = nullptr;
    QCheckBox* m_skipWaitRegMemCheck = nullptr;
    QCheckBox* m_disableGnmDetilerTextureSizeCheck = nullptr;
    QCheckBox* m_disableSgprInitHackCheck = nullptr;
    QCheckBox* m_clampGpuBuffersCheck = nullptr;
    QCheckBox* m_skipBindlessBuffersCheck = nullptr;
    QCheckBox* m_forceInitSceCompositorCheck = nullptr;

    // GPU Device
    QSpinBox* m_gpuDeviceIdSpin = nullptr;
};
