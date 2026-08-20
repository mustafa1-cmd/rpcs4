// SPDX-FileCopyrightText: 2024 RPCS4 Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QWidget>

class QComboBox;
class QCheckBox;
class QGroupBox;

class GpuSettingsWidget : public QWidget {
    Q_OBJECT

public:
    explicit GpuSettingsWidget(QWidget* parent = nullptr);

    void loadSettings();
    void saveSettings();

private:
    void setupUi();

    // Rendering group
    QComboBox* m_rendererCombo = nullptr;
    QComboBox* m_resolutionCombo = nullptr;
    QComboBox* m_resolutionScaleCombo = nullptr;
    QComboBox* m_aspectRatioCombo = nullptr;

    // Display group
    QCheckBox* m_vsyncCheck = nullptr;
    QComboBox* m_vsyncModeCombo = nullptr;
    QCheckBox* m_fullScreenCheck = nullptr;

    // Shaders group
    QComboBox* m_shaderCompilationCombo = nullptr;
    QCheckBox* m_shaderCacheCheck = nullptr;

    // Anti-Aliasing group
    QComboBox* m_antiAliasingCombo = nullptr;
    QComboBox* m_anisotropicCombo = nullptr;

    // Resolution presets for lookup
    struct ResolutionPreset {
        int width;
        int height;
    };
    QList<ResolutionPreset> m_resolutionPresets;
};
