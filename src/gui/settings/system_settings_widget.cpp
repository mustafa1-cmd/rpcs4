// SPDX-FileCopyrightText: 2024 RPCS4 Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "gui/settings/system_settings_widget.hpp"
#include "util/config.hpp"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QSpinBox>
#include <QFileDialog>
#include <QDesktopServices>
#include <QUrl>

SystemSettingsWidget::SystemSettingsWidget(QWidget* parent)
    : QWidget(parent) {
    setupUi();
}

void SystemSettingsWidget::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(12);

    // Page title
    auto* titleLabel = new QLabel(tr("System Configuration"));
    titleLabel->setObjectName("settingsPageTitle");
    titleLabel->setStyleSheet(
        "QLabel#settingsPageTitle {"
        "  font-size: 18px;"
        "  font-weight: bold;"
        "  color: #e94560;"
        "  padding-bottom: 6px;"
        "}");
    mainLayout->addWidget(titleLabel);

    // --- Console Group ---
    auto* consoleGroup = new QGroupBox(tr("Console"));
    consoleGroup->setObjectName("systemConsoleGroup");
    auto* consoleForm = new QFormLayout(consoleGroup);
    consoleForm->setContentsMargins(10, 18, 10, 10);
    consoleForm->setSpacing(10);
    consoleForm->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);

    // Console Language
    m_languageCombo = new QComboBox();
    m_languageCombo->setObjectName("consoleLanguageCombo");
    const QStringList languages = {
        tr("English"),
        tr("Japanese"),
        tr("French"),
        tr("Spanish"),
        tr("German"),
        tr("Italian"),
        tr("Portuguese"),
        tr("Russian"),
        tr("Korean"),
        tr("Chinese Traditional"),
        tr("Chinese Simplified"),
    };
    m_languageCombo->addItems(languages);
    m_languageCombo->setToolTip(
        tr("Select the system language for the emulated PS4 console."));
    consoleForm->addRow(tr("Console Language:"), m_languageCombo);

    // Console Region
    m_regionCombo = new QComboBox();
    m_regionCombo->setObjectName("consoleRegionCombo");
    const QStringList regions = {
        tr("Automatic"),
        tr("Japan"),
        tr("America"),
        tr("Europe"),
        tr("Asia"),
        tr("Oceania"),
    };
    m_regionCombo->addItems(regions);
    m_regionCombo->setToolTip(
        tr("Select the console region.
"
           "Automatic will match the game's region."));
    consoleForm->addRow(tr("Console Region:"), m_regionCombo);

    mainLayout->addWidget(consoleGroup);

    // --- Firmware Group ---
    auto* firmwareGroup = new QGroupBox(tr("Firmware"));
    firmwareGroup->setObjectName("systemFirmwareGroup");
    auto* firmwareForm = new QFormLayout(firmwareGroup);
    firmwareForm->setContentsMargins(10, 18, 10, 10);
    firmwareForm->setSpacing(10);
    firmwareForm->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);

    m_firmwareVersionLabel = new QLabel(tr("Not Installed"));
    m_firmwareVersionLabel->setObjectName("firmwareVersionLabel");
    m_firmwareVersionLabel->setStyleSheet(
        "QLabel#firmwareVersionLabel { color: #e94560; font-weight: bold; }");
    m_firmwareVersionLabel->setToolTip(
        tr("Shows the currently installed PS4 firmware version."));
    firmwareForm->addRow(tr("Firmware Version:"), m_firmwareVersionLabel);

    m_installFirmwareBtn = new QPushButton(tr("Install Firmware..."));
    m_installFirmwareBtn->setObjectName("installFirmwareBtn");
    m_installFirmwareBtn->setToolTip(
        tr("Install PS4 system firmware from a .pkg file.
"
           "This is required to run most games."));
    connect(m_installFirmwareBtn, &QPushButton::clicked, this, &SystemSettingsWidget::onInstallFirmware);
    firmwareForm->addRow(m_installFirmwareBtn);

    mainLayout->addWidget(firmwareGroup);

    // --- Paths Group ---
    auto* pathsGroup = new QGroupBox(tr("Paths"));
    pathsGroup->setObjectName("systemPathsGroup");
    auto* pathsForm = new QFormLayout(pathsGroup);
    pathsForm->setContentsMargins(10, 18, 10, 10);
    pathsForm->setSpacing(10);
    pathsForm->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);

    // Helper to create a path row
    auto createPathRow = [&](const QString& objectName,
                              QLineEdit*& lineEdit,
                              QPushButton*& browseBtn,
                              const QString& placeholder,
                              const QString& tooltip) -> QHBoxLayout* {
        auto* row = new QHBoxLayout();
        row->setSpacing(6);

        lineEdit = new QLineEdit();
        lineEdit->setObjectName(objectName);
        lineEdit->setPlaceholderText(placeholder);
        lineEdit->setToolTip(tooltip);

        browseBtn = new QPushButton(tr("Browse..."));
        browseBtn->setObjectName(objectName + "BrowseBtn");
        browseBtn->setFixedWidth(90);

        row->addWidget(lineEdit, 1);
        row->addWidget(browseBtn);
        return row;
    };

    QPushButton* browseGameInstall = nullptr;
    auto* gameInstallRow = createPathRow(
        "gameInstallDirEdit", m_gameInstallDirEdit, browseGameInstall,
        tr("./games"),
        tr("Directory where game data is stored."));
    connect(browseGameInstall, &QPushButton::clicked, this, &SystemSettingsWidget::onBrowseGameInstallDir);
    pathsForm->addRow(tr("Game Install Dir:"), gameInstallRow);

    QPushButton* browseSystem = nullptr;
    auto* systemRow = createPathRow(
        "systemDirEdit", m_systemDirEdit, browseSystem,
        tr("./system"),
        tr("PS4 system files directory (required for firmware)."));
    connect(browseSystem, &QPushButton::clicked, this, &SystemSettingsWidget::onBrowseSystemDir);
    pathsForm->addRow(tr("System Directory:"), systemRow);

    QPushButton* browseSystemEx = nullptr;
    auto* systemExRow = createPathRow(
        "systemExDirEdit", m_systemExDirEdit, browseSystemEx,
        tr("./system_ex"),
        tr("Extended system files directory."));
    connect(browseSystemEx, &QPushButton::clicked, this, &SystemSettingsWidget::onBrowseSystemExDir);
    pathsForm->addRow(tr("System Ex Directory:"), systemExRow);

    QPushButton* browseSysmodules = nullptr;
    auto* sysmodulesRow = createPathRow(
        "sysmodulesDirEdit", m_sysmodulesDirEdit, browseSysmodules,
        tr(""),
        tr("Directory containing additional system modules (.sprx files)."));
    connect(browseSysmodules, &QPushButton::clicked, this, &SystemSettingsWidget::onBrowseSysmodulesDir);
    pathsForm->addRow(tr("Sysmodules Dir:"), sysmodulesRow);

    mainLayout->addWidget(pathsGroup);

    // --- User Group ---
    auto* userGroup = new QGroupBox(tr("User"));
    userGroup->setObjectName("systemUserGroup");
    auto* userForm = new QFormLayout(userGroup);
    userForm->setContentsMargins(10, 18, 10, 10);
    userForm->setSpacing(10);
    userForm->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);

    m_userIdSpin = new QSpinBox();
    m_userIdSpin->setObjectName("userIdSpin");
    m_userIdSpin->setRange(1, 16);
    m_userIdSpin->setToolTip(
        tr("The active user ID for the emulated console."));
    userForm->addRow(tr("User ID:"), m_userIdSpin);

    m_openUserDataBtn = new QPushButton(tr("Open Directory"));
    m_openUserDataBtn->setObjectName("openUserDataBtn");
    m_openUserDataBtn->setToolTip(
        tr("Open the user data directory in the system file manager."));
    connect(m_openUserDataBtn, &QPushButton::clicked, this, &SystemSettingsWidget::onOpenUserDataDir);
    userForm->addRow(tr("User Data:"), m_openUserDataBtn);

    mainLayout->addWidget(userGroup);

    // --- Storage Group ---
    auto* storageGroup = new QGroupBox(tr("Storage"));
    storageGroup->setObjectName("systemStorageGroup");
    auto* storageForm = new QFormLayout(storageGroup);
    storageForm->setContentsMargins(10, 18, 10, 10);
    storageForm->setSpacing(10);
    storageForm->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);

    m_openSystemStorageBtn = new QPushButton(tr("Open Directory"));
    m_openSystemStorageBtn->setObjectName("openSystemStorageBtn");
    m_openSystemStorageBtn->setToolTip(
        tr("Open the system storage directory in the system file manager."));
    connect(m_openSystemStorageBtn, &QPushButton::clicked, this, &SystemSettingsWidget::onOpenSystemStorage);
    storageForm->addRow(tr("System Storage:"), m_openSystemStorageBtn);

    mainLayout->addWidget(storageGroup);
    mainLayout->addStretch();
}

void SystemSettingsWidget::loadSettings() {
    auto& settings = EmuSettings::instance();

    // Console Language
    const QString lang = settings.consoleLanguage();
    for (int i = 0; i < m_languageCombo->count(); ++i) {
        if (m_languageCombo->itemText(i) == lang) {
            m_languageCombo->setCurrentIndex(i);
            break;
        }
    }

    // Console Region
    const QString region = settings.consoleRegion();
    for (int i = 0; i < m_regionCombo->count(); ++i) {
        if (m_regionCombo->itemText(i) == region) {
            m_regionCombo->setCurrentIndex(i);
            break;
        }
    }

    // Firmware
    if (settings.firmwareInstalled()) {
        const QString version = settings.firmwareVersion();
        m_firmwareVersionLabel->setText(version.isEmpty() ? tr("Installed") : version);
        m_firmwareVersionLabel->setStyleSheet(
            "QLabel#firmwareVersionLabel { color: #40916c; font-weight: bold; }");
    } else {
        m_firmwareVersionLabel->setText(tr("Not Installed"));
        m_firmwareVersionLabel->setStyleSheet(
            "QLabel#firmwareVersionLabel { color: #e94560; font-weight: bold; }");
    }

    // Paths
    m_gameInstallDirEdit->setText(settings.gameInstallDir());
    m_systemDirEdit->setText(settings.systemDir());
    m_systemExDirEdit->setText(settings.systemExDir());
    m_sysmodulesDirEdit->setText(settings.sysmodulesDir());

    // User
    m_userIdSpin->setValue(settings.userId());
}

void SystemSettingsWidget::saveSettings() {
    auto& settings = EmuSettings::instance();

    settings.setConsoleLanguage(m_languageCombo->currentText());
    settings.setConsoleRegion(m_regionCombo->currentText());
    settings.setGameInstallDir(m_gameInstallDirEdit->text());
    settings.setSystemDir(m_systemDirEdit->text());
    settings.setSystemExDir(m_systemExDirEdit->text());
    settings.setSysmodulesDir(m_sysmodulesDirEdit->text());
    settings.setUserId(m_userIdSpin->value());
}

void SystemSettingsWidget::onBrowseGameInstallDir() {
    const QString dir = QFileDialog::getExistingDirectory(
        this, tr("Select Game Install Directory"), m_gameInstallDirEdit->text());
    if (!dir.isEmpty()) {
        m_gameInstallDirEdit->setText(dir);
    }
}

void SystemSettingsWidget::onBrowseSystemDir() {
    const QString dir = QFileDialog::getExistingDirectory(
        this, tr("Select System Directory"), m_systemDirEdit->text());
    if (!dir.isEmpty()) {
        m_systemDirEdit->setText(dir);
    }
}

void SystemSettingsWidget::onBrowseSystemExDir() {
    const QString dir = QFileDialog::getExistingDirectory(
        this, tr("Select System Ex Directory"), m_systemExDirEdit->text());
    if (!dir.isEmpty()) {
        m_systemExDirEdit->setText(dir);
    }
}

void SystemSettingsWidget::onBrowseSysmodulesDir() {
    const QString dir = QFileDialog::getExistingDirectory(
        this, tr("Select Sysmodules Directory"), m_sysmodulesDirEdit->text());
    if (!dir.isEmpty()) {
        m_sysmodulesDirEdit->setText(dir);
    }
}

void SystemSettingsWidget::onInstallFirmware() {
    const QString file = QFileDialog::getOpenFileName(
        this, tr("Select Firmware Package"), QString(),
        tr("PS4 Firmware Package (*.pkg);;All Files (*)"));
    if (!file.isEmpty()) {
        // TODO: Implement firmware installation
        // For now, update the firmware version label as a placeholder
        m_firmwareVersionLabel->setText(tr("Installing..."));
        m_firmwareVersionLabel->setStyleSheet(
            "QLabel#firmwareVersionLabel { color: #f0ad4e; font-weight: bold; }");
    }
}

void SystemSettingsWidget::onOpenUserDataDir() {
    const QString path = EmuSettings::instance().userDataDir();
    QDesktopServices::openUrl(QUrl::fromLocalFile(path));
}

void SystemSettingsWidget::onOpenSystemStorage() {
    const QString sysDir = EmuSettings::instance().systemDir();
    const QString path = sysDir.isEmpty() ? QStringLiteral(".") : sysDir;
    QDesktopServices::openUrl(QUrl::fromLocalFile(path));
}
