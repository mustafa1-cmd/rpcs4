// SPDX-FileCopyrightText: 2024 RPCS4 Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QDialog>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>

// ============================================================================
// AboutDialog - Modern About dialog for RPCS4
// ============================================================================
//
// Displays application name, version, build info, description, and links.
// A centered, clean layout with the application icon at the top.
//

class AboutDialog : public QDialog {
    Q_OBJECT

public:
    explicit AboutDialog(QWidget* parent = nullptr);
    ~AboutDialog() override;

private slots:
    void onOpenGitHub();
    void onCheckForUpdates();

private:
    void setupUi();
    void setupConnections();
};
