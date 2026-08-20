// SPDX-FileCopyrightText: 2024 RPCS4 Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "gui/settings/cpu_settings_widget.hpp"
#include "util/config.hpp"

#include <QFormLayout>
#include <QGroupBox>
#include <QComboBox>
#include <QCheckBox>
#include <QVBoxLayout>
#include <QLabel>

CpuSettingsWidget::CpuSettingsWidget(QWidget* parent)
    : QWidget(parent) {
    setupUi();
}

void CpuSettingsWidget::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(12);

    // Page title
    auto* titleLabel = new QLabel(tr("CPU Configuration"));
    titleLabel->setObjectName("settingsPageTitle");
    titleLabel->setStyleSheet(
        "QLabel#settingsPageTitle {"
        "  font-size: 18px;"
        "  font-weight: bold;"
        "  color: #e94560;"
        "  padding-bottom: 6px;"
        "}");
    mainLayout->addWidget(titleLabel);

    // Main form
    m_formLayout = new QFormLayout();
    m_formLayout->setContentsMargins(10, 10, 10, 10);
    m_formLayout->setSpacing(12);
    m_formLayout->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);

    // CPU Backend
    m_cpuBackendCombo = new QComboBox();
    m_cpuBackendCombo->setObjectName("cpuBackendCombo");
    m_cpuBackendCombo->addItem(tr("Native"), static_cast<int>(EmuSettings::CpuBackend::Native));
    m_cpuBackendCombo->addItem(tr("Recompiler"), static_cast<int>(EmuSettings::CpuBackend::Recompiler));
    m_cpuBackendCombo->setToolTip(
        tr("Select the CPU execution backend.\n"
           "Native: Uses the host CPU directly for best performance.\n"
           "Recompiler: Dynamically recompiles PS4 code to host code."));
    m_formLayout->addRow(tr("CPU Backend:"), m_cpuBackendCombo);

    // Thread Scheduler
    m_threadSchedulerCombo = new QComboBox();
    m_threadSchedulerCombo->setObjectName("threadSchedulerCombo");
    m_threadSchedulerCombo->addItem(tr("Operating System"), static_cast<int>(EmuSettings::ThreadScheduler::OS));
    m_threadSchedulerCombo->addItem(tr("RPCS4"), static_cast<int>(EmuSettings::ThreadScheduler::RPCS4));
    m_threadSchedulerCombo->setToolTip(
        tr("Select the thread scheduling policy.\n"
           "Operating System: Let the OS schedule threads (recommended).\n"
           "RPCS4: Use RPCS4's internal thread scheduler."));
    m_formLayout->addRow(tr("Thread Scheduler:"), m_threadSchedulerCombo);

    mainLayout->addLayout(m_formLayout);

    // Advanced Group
    m_advancedGroup = new QGroupBox(tr("Advanced"));
    m_advancedGroup->setObjectName("cpuAdvancedGroup");
    m_advancedFormLayout = new QFormLayout(m_advancedGroup);
    m_advancedFormLayout->setContentsMargins(10, 18, 10, 10);
    m_advancedFormLayout->setSpacing(10);
    m_advancedFormLayout->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);

    m_fastMemoryCheck = new QCheckBox(tr("Enable Fast Memory"));
    m_fastMemoryCheck->setObjectName("fastMemoryCheck");
    m_fastMemoryCheck->setToolTip(
        tr("Uses a faster memory access method. May improve performance "
           "but can cause issues with some games."));
    m_advancedFormLayout->addRow(m_fastMemoryCheck);

    m_threadAffinityCheck = new QCheckBox(tr("Enable Thread Affinity"));
    m_threadAffinityCheck->setObjectName("threadAffinityCheck");
    m_threadAffinityCheck->setToolTip(
        tr("Binds emulation threads to specific CPU cores. This can improve "
           "performance by reducing cache misses on some systems."));
    m_advancedFormLayout->addRow(m_threadAffinityCheck);

    m_unsafeOptimizationsCheck = new QCheckBox(tr("Enable Unsafe Optimizations"));
    m_unsafeOptimizationsCheck->setObjectName("unsafeOptimizationsCheck");
    m_unsafeOptimizationsCheck->setToolTip(
        tr("Enables aggressive optimizations that may break some games. "
           "Only enable if you know what you are doing."));
    m_advancedFormLayout->addRow(m_unsafeOptimizationsCheck);

    mainLayout->addWidget(m_advancedGroup);

    mainLayout->addStretch();
}

void CpuSettingsWidget::loadSettings() {
    auto& settings = EmuSettings::instance();

    const auto cpuBackend = settings.cpuBackend();
    for (int i = 0; i < m_cpuBackendCombo->count(); ++i) {
        if (m_cpuBackendCombo->itemData(i).toInt() == static_cast<int>(cpuBackend)) {
            m_cpuBackendCombo->setCurrentIndex(i);
            break;
        }
    }

    const auto scheduler = settings.threadScheduler();
    for (int i = 0; i < m_threadSchedulerCombo->count(); ++i) {
        if (m_threadSchedulerCombo->itemData(i).toInt() == static_cast<int>(scheduler)) {
            m_threadSchedulerCombo->setCurrentIndex(i);
            break;
        }
    }

    m_fastMemoryCheck->setChecked(settings.enableFastMemory());
    m_threadAffinityCheck->setChecked(settings.enableThreadAffinity());
    m_unsafeOptimizationsCheck->setChecked(settings.enableUnsafeOptimizations());
}

void CpuSettingsWidget::saveSettings() {
    auto& settings = EmuSettings::instance();

    settings.setCpuBackend(static_cast<EmuSettings::CpuBackend>(
        m_cpuBackendCombo->currentData().toInt()));
    settings.setThreadScheduler(static_cast<EmuSettings::ThreadScheduler>(
        m_threadSchedulerCombo->currentData().toInt()));
    settings.setEnableFastMemory(m_fastMemoryCheck->isChecked());
    settings.setEnableThreadAffinity(m_threadAffinityCheck->isChecked());
    settings.setEnableUnsafeOptimizations(m_unsafeOptimizationsCheck->isChecked());
}
