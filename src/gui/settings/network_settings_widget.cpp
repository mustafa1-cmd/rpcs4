// SPDX-FileCopyrightText: 2024 RPCS4 Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "gui/settings/network_settings_widget.hpp"
#include "util/config.hpp"

#include <QVBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QCheckBox>
#include <QLineEdit>
#include <QLabel>
#include <QRegularExpression>
#include <QIntValidator>

NetworkSettingsWidget::NetworkSettingsWidget(QWidget* parent)
    : QWidget(parent) {
    setupUi();
}

void NetworkSettingsWidget::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(12);

    // Page title
    auto* titleLabel = new QLabel(tr("Network Configuration"));
    titleLabel->setObjectName("settingsPageTitle");
    titleLabel->setStyleSheet(
        "QLabel#settingsPageTitle {"
        "  font-size: 18px;"
        "  font-weight: bold;"
        "  color: #e94560;"
        "  padding-bottom: 6px;"
        "}");
    mainLayout->addWidget(titleLabel);

    // --- Connection Group ---
    auto* connectionGroup = new QGroupBox(tr("Connection"));
    connectionGroup->setObjectName("networkConnectionGroup");
    auto* connectionForm = new QFormLayout(connectionGroup);
    connectionForm->setContentsMargins(10, 18, 10, 10);
    connectionForm->setSpacing(10);
    connectionForm->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);

    m_enableNetworkCheck = new QCheckBox(tr("Enable Network"));
    m_enableNetworkCheck->setObjectName("enableNetworkCheck");
    m_enableNetworkCheck->setToolTip(
        tr("Enable network emulation for the PS4 console.\n"
           "Required for online features, PSN, and game updates."));
    connectionForm->addRow(m_enableNetworkCheck);

    mainLayout->addWidget(connectionGroup);

    // --- DNS Group ---
    auto* dnsGroup = new QGroupBox(tr("DNS"));
    dnsGroup->setObjectName("networkDnsGroup");
    auto* dnsForm = new QFormLayout(dnsGroup);
    dnsForm->setContentsMargins(10, 18, 10, 10);
    dnsForm->setSpacing(10);
    dnsForm->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);

    m_dnsServerEdit = new QLineEdit();
    m_dnsServerEdit->setObjectName("dnsServerEdit");
    m_dnsServerEdit->setPlaceholderText(tr("8.8.8.8"));
    // Basic IP address validation (not strict but helpful)
    auto* ipValidator = new QRegularExpressionValidator(
        QRegularExpression(
            QStringLiteral(R"(^(?:(?:25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.){3}(?:25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)$)")),
        m_dnsServerEdit);
    m_dnsServerEdit->setValidator(ipValidator);
    m_dnsServerEdit->setToolTip(
        tr("DNS server address for network resolution.\n"
           "Default: 8.8.8.8 (Google DNS).\n"
           "Other options: 1.1.1.1 (Cloudflare), 9.9.9.9 (Quad9)."));
    dnsForm->addRow(tr("DNS Server:"), m_dnsServerEdit);

    mainLayout->addWidget(dnsGroup);

    // --- PSN Group ---
    auto* psnGroup = new QGroupBox(tr("PSN"));
    psnGroup->setObjectName("networkPsnGroup");
    auto* psnForm = new QFormLayout(psnGroup);
    psnForm->setContentsMargins(10, 18, 10, 10);
    psnForm->setSpacing(10);
    psnForm->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);

    m_psnStatusLabel = new QLabel(tr("Disconnected"));
    m_psnStatusLabel->setObjectName("psnStatusLabel");
    m_psnStatusLabel->setStyleSheet(
        "QLabel#psnStatusLabel { color: #e94560; font-weight: bold; }");
    m_psnStatusLabel->setToolTip(
        tr("Current PlayStation Network connection status.\n"
           "PSN connectivity is not yet implemented."));
    psnForm->addRow(tr("PSN Status:"), m_psnStatusLabel);

    mainLayout->addWidget(psnGroup);
    mainLayout->addStretch();
}

void NetworkSettingsWidget::loadSettings() {
    auto& settings = EmuSettings::instance();
    m_enableNetworkCheck->setChecked(settings.enableNetwork());
    // DNS is not persisted yet in EmuSettings, use default
    m_dnsServerEdit->setText(QStringLiteral("8.8.8.8"));
}

void NetworkSettingsWidget::saveSettings() {
    auto& settings = EmuSettings::instance();
    settings.setEnableNetwork(m_enableNetworkCheck->isChecked());
}
