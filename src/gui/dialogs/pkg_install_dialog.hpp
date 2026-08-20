// SPDX-FileCopyrightText: 2024 RPCS4 Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QDialog>
#include <QLineEdit>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QFileInfo>

// ============================================================================
// PkgInstallDialog - Dialog for installing .pkg game packages
// ============================================================================
//
// Supports selecting one or more .pkg files, choosing an install directory,
// and running a simulated installation with progress feedback.
//

class PkgInstallDialog : public QDialog {
    Q_OBJECT

public:
    explicit PkgInstallDialog(QWidget* parent = nullptr);
    ~PkgInstallDialog() override;

private slots:
    void onBrowsePkgFile();
    void onBrowseInstallDir();
    void onInstall();
    void onCancel();
    void onFileSelectionChanged();

private:
    void setupUi();
    void setupConnections();
    void updateFileInfo();
    void setInstallState(bool installing);
    void simulateInstall();

    // Attempt a basic PKG header read to get a title ID.
    // Returns the detected type string and title ID.
    struct PkgHeaderInfo {
        QString type;
        QString titleId;
        bool valid;
    };
    PkgHeaderInfo readPkgHeader(const QString& path) const;

    // Format file size in human-readable form
    static QString formatFileSize(qint64 bytes);

    // UI components
    QLineEdit* m_filePathEdit = nullptr;
    QPushButton* m_fileBrowseBtn = nullptr;
    QLineEdit* m_installDirEdit = nullptr;
    QPushButton* m_dirBrowseBtn = nullptr;

    // File info labels
    QLabel* m_fileNameLabel = nullptr;
    QLabel* m_fileSizeLabel = nullptr;
    QLabel* m_fileTypeLabel = nullptr;

    // Progress
    QProgressBar* m_progressBar = nullptr;
    QLabel* m_statusLabel = nullptr;

    // Buttons
    QPushButton* m_installBtn = nullptr;
    QPushButton* m_cancelBtn = nullptr;

    // State
    bool m_installing = false;
    bool m_cancelRequested = false;

    // File info
    QFileInfo m_selectedFile;
    PkgHeaderInfo m_pkgInfo{};
};
