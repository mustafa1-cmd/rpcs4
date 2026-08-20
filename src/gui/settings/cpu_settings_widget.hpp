// SPDX-FileCopyrightText: 2024 RPCS4 Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QWidget>

class QComboBox;
class QCheckBox;
class QFormLayout;
class QGroupBox;

class CpuSettingsWidget : public QWidget {
    Q_OBJECT

public:
    explicit CpuSettingsWidget(QWidget* parent = nullptr);

    void loadSettings();
    void saveSettings();

private:
    void setupUi();

    QFormLayout* m_formLayout = nullptr;
    QGroupBox* m_advancedGroup = nullptr;
    QFormLayout* m_advancedFormLayout = nullptr;

    QComboBox* m_cpuBackendCombo = nullptr;
    QComboBox* m_threadSchedulerCombo = nullptr;
    QCheckBox* m_fastMemoryCheck = nullptr;
    QCheckBox* m_threadAffinityCheck = nullptr;
    QCheckBox* m_unsafeOptimizationsCheck = nullptr;
};
