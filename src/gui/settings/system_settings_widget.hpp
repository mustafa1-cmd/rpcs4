// SPDX-FileCopyrightText: 2024 RPCS4 Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QWidget>

class QComboBox;
class QLineEdit;
class QPushButton;
class QSpinBox;
class QLabel;

class SystemSettingsWidget : public QWidget {
    Q_OBJECT

public:
    explicit SystemSettingsWidget(QWidget* parent = nullptr);

    void loadSettings();
    void saveSettings();

private slots:
    void onBrowseGameInstallDir();
    void onBrowseSystemDir();
    void onBrowseSystemExDir();
    void onBrowseSysmodulesDir();
    void onInstallFirmware();
    void onOpenUserDataDir();
    void onOpenSystemStorage();

private:
    void setupUi();

    // Console
    QComboBox* m_languageCombo = nullptr;
    QComboBox* m_regionCombo = nullptr;

    // Firmware
    QLabel* m_firmwareVersionLabel = nullptr;
    QPushButton* m_installFirmwareBtn = nullptr;

    // Paths
    QLineEdit* m_gameInstallDirEdit = nullptr;
    QLineEdit* m_systemDirEdit = nullptr;
    QLineEdit* m_systemExDirEdit = nullptr;
    QLineEdit* m_sysmodulesDirEdit = nullptr;

    // User
    QSpinBox* m_userIdSpin = nullptr;
    QPushButton* m_openUserDataBtn = nullptr;

    // Storage
    QPushButton* m_openSystemStorageBtn = nullptr;
};
