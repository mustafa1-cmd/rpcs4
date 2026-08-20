// SPDX-FileCopyrightText: 2024 RPCS4 Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QWidget>

class QComboBox;
class QCheckBox;
class QSlider;
class QLabel;
class QSpinBox;
class QGroupBox;

class AudioSettingsWidget : public QWidget {
    Q_OBJECT

public:
    explicit AudioSettingsWidget(QWidget* parent = nullptr);

    void loadSettings();
    void saveSettings();

private:
    void setupUi();

    QGroupBox* m_outputGroup = nullptr;
    QComboBox* m_audioBackendCombo = nullptr;
    QComboBox* m_outputDeviceCombo = nullptr;
    QSlider* m_volumeSlider = nullptr;
    QLabel* m_volumeLabel = nullptr;
    QCheckBox* m_audioEnabledCheck = nullptr;
    QSpinBox* m_audioBufferSpin = nullptr;
};
