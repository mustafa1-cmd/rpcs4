// SPDX-FileCopyrightText: 2024 RPCS4 Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QDialog>
#include <QLineEdit>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QCheckBox>
#include <QFileInfo>

// ============================================================================
// FirmwareInstallDialog - Dialog for installing PS4 system firmware
// ============================================================================
//
// Requires user to select a firmware file, shows current/new version info,
// demands a confirmation checkbox before the Install button is enabled.
//

class FirmwareInstallDialog : public QDialog {
    Q_OBJECT

public:
    explicit FirmwareInstallDialog(QWidget* parent = nullptr);
    ~FirmwareInstallDialog() override;

private slots:
    void onBrowseFirmware();
    void onInstall();
    void onCancel();
    void onConfirmationToggled(bool checked);

private:
    void setupUi();
    void setupConnections();
    void updateFirmwareInfo();
    void setInstallState(bool installing);
    void simulateInstall();

    // Try to detect firmware version from the filename.
    // E.g. "PS4UPDATE_PUP_1102.pkg" -> "11.02"
    static QString detectFirmwareVersion(const QString& filename);

    // Format file size
    static QString formatFileSize(qint64 bytes);

    // UI components
    QLabel* m_warningLabel = nullptr;
    QLineEdit* m_filePathEdit = nullptr;
    QPushButton* m_fileBrowseBtn = nullptr;
    QLabel* m_currentVersionLabel = nullptr;
    QLabel* m_newVersionLabel = nullptr;
    QProgressBar* m_progressBar = nullptr;
    QLabel* m_statusLabel = nullptr;
    QCheckBox* m_confirmCheck = nullptr;
    QPushButton* m_installBtn = nullptr;
    QPushButton* m_cancelBtn = nullptr;

    // State
    bool m_installing = false;
    bool m_cancelRequested = false;
    QString m_detectedVersion;
    QFileInfo m_selectedFile;
};
