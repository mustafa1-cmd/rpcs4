// SPDX-FileCopyrightText: 2024 RPCS4 Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QWidget>

class QCheckBox;
class QLineEdit;
class QLabel;

class NetworkSettingsWidget : public QWidget {
    Q_OBJECT

public:
    explicit NetworkSettingsWidget(QWidget* parent = nullptr);

    void loadSettings();
    void saveSettings();

private:
    void setupUi();

    QCheckBox* m_enableNetworkCheck = nullptr;
    QLineEdit* m_dnsServerEdit = nullptr;
    QLabel* m_psnStatusLabel = nullptr;
};
