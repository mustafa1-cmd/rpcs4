// SPDX-FileCopyrightText: 2024 RPCS4 Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "gui/settings/audio_settings_widget.hpp"
#include "util/config.hpp"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QComboBox>
#include <QCheckBox>
#include <QSlider>
#include <QLabel>
#include <QSpinBox>

AudioSettingsWidget::AudioSettingsWidget(QWidget* parent)
    : QWidget(parent) {
    setupUi();
}

void AudioSettingsWidget::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(12);

    // Page title
    auto* titleLabel = new QLabel(tr("Audio Configuration"));
    titleLabel->setObjectName("settingsPageTitle");
    titleLabel->setStyleSheet(
        "QLabel#settingsPageTitle {"
        "  font-size: 18px;"
        "  font-weight: bold;"
        "  color: #e94560;"
        "  padding-bottom: 6px;"
        "}");
    mainLayout->addWidget(titleLabel);

    // Output Group
    m_outputGroup = new QGroupBox(tr("Output"));
    m_outputGroup->setObjectName("audioOutputGroup");
    auto* outputForm = new QFormLayout(m_outputGroup);
    outputForm->setContentsMargins(10, 18, 10, 10);
    outputForm->setSpacing(10);
    outputForm->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);

    // Audio Backend
    m_audioBackendCombo = new QComboBox();
    m_audioBackendCombo->setObjectName("audioBackendCombo");
    m_audioBackendCombo->addItem(tr("Cubeb"), static_cast<int>(EmuSettings::AudioBackend::Cubeb));
    m_audioBackendCombo->addItem(tr("SDL2"), static_cast<int>(EmuSettings::AudioBackend::SDL2));
    m_audioBackendCombo->setToolTip(
        tr("Select the audio output backend.\n"
           "Cubeb: Cross-platform audio library (recommended).\n"
           "SDL2: Use SDL2 for audio output."));
    outputForm->addRow(tr("Audio Backend:"), m_audioBackendCombo);

    // Output Device
    m_outputDeviceCombo = new QComboBox();
    m_outputDeviceCombo->setObjectName("outputDeviceCombo");
    m_outputDeviceCombo->addItem(tr("Default Device"), QStringLiteral("default"));
    m_outputDeviceCombo->addItem(tr("Primary Audio"), QStringLiteral("primary"));
    m_outputDeviceCombo->addItem(tr("HDMI"), QStringLiteral("hdmi"));
    m_outputDeviceCombo->addItem(tr("Headphones"), QStringLiteral("headphones"));
    m_outputDeviceCombo->addItem(tr("Speaker"), QStringLiteral("speaker"));
    m_outputDeviceCombo->setToolTip(
        tr("Select the audio output device.\n"
           "Devices will be populated dynamically from the audio backend in a future update."));
    outputForm->addRow(tr("Output Device:"), m_outputDeviceCombo);

    // Master Volume
    auto* volumeLayout = new QHBoxLayout();
    m_volumeSlider = new QSlider(Qt::Horizontal);
    m_volumeSlider->setObjectName("volumeSlider");
    m_volumeSlider->setRange(0, 100);
    m_volumeSlider->setValue(100);
    m_volumeSlider->setToolTip(
        tr("Set the master audio volume (0-100%)."));

    m_volumeLabel = new QLabel(QStringLiteral("100%"));
    m_volumeLabel->setObjectName("volumeLabel");
    m_volumeLabel->setMinimumWidth(42);
    m_volumeLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    volumeLayout->addWidget(m_volumeSlider, 1);
    volumeLayout->addWidget(m_volumeLabel);
    outputForm->addRow(tr("Master Volume:"), volumeLayout);

    // Enable Audio
    m_audioEnabledCheck = new QCheckBox(tr("Enable Audio"));
    m_audioEnabledCheck->setObjectName("audioEnabledCheck");
    m_audioEnabledCheck->setToolTip(
        tr("Enable or disable audio output entirely.\n"
           "Disable to improve performance if audio is not needed."));
    outputForm->addRow(m_audioEnabledCheck);

    // Audio Buffer
    m_audioBufferSpin = new QSpinBox();
    m_audioBufferSpin->setObjectName("audioBufferSpin");
    m_audioBufferSpin->setRange(10, 500);
    m_audioBufferSpin->setSuffix(QStringLiteral(" ms"));
    m_audioBufferSpin->setValue(100);
    m_audioBufferSpin->setToolTip(
        tr("Audio buffer size in milliseconds.\n"
           "Lower values reduce audio latency but may cause crackling.\n"
           "Higher values increase latency but improve stability.\n"
           "Recommended: 50-150 ms."));
    outputForm->addRow(tr("Audio Buffer:"), m_audioBufferSpin);

    mainLayout->addWidget(m_outputGroup);
    mainLayout->addStretch();

    // Connect volume slider to label update
    connect(m_volumeSlider, &QSlider::valueChanged, this, [this](int value) {
        m_volumeLabel->setText(tr("%1%").arg(value));
    });
}

void AudioSettingsWidget::loadSettings() {
    auto& settings = EmuSettings::instance();

    // Audio Backend
    const auto backend = settings.audioBackend();
    for (int i = 0; i < m_audioBackendCombo->count(); ++i) {
        if (m_audioBackendCombo->itemData(i).toInt() == static_cast<int>(backend)) {
            m_audioBackendCombo->setCurrentIndex(i);
            break;
        }
    }

    // Output Device
    const auto device = settings.audioOutputDevice();
    for (int i = 0; i < m_outputDeviceCombo->count(); ++i) {
        if (m_outputDeviceCombo->itemData(i).toString() == device) {
            m_outputDeviceCombo->setCurrentIndex(i);
            break;
        }
    }

    // Volume
    const int volume = settings.masterVolume();
    m_volumeSlider->setValue(volume);
    m_volumeLabel->setText(tr("%1%").arg(volume));

    // Enable Audio
    m_audioEnabledCheck->setChecked(settings.audioEnabled());

    // Audio Buffer
    m_audioBufferSpin->setValue(settings.audioBufferMs());
}

void AudioSettingsWidget::saveSettings() {
    auto& settings = EmuSettings::instance();

    settings.setAudioBackend(static_cast<EmuSettings::AudioBackend>(
        m_audioBackendCombo->currentData().toInt()));
    settings.setAudioOutputDevice(m_outputDeviceCombo->currentData().toString());
    settings.setMasterVolume(m_volumeSlider->value());
    settings.setAudioEnabled(m_audioEnabledCheck->isChecked());
    settings.setAudioBufferMs(m_audioBufferSpin->value());
}
