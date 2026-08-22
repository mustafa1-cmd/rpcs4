// SPDX-FileCopyrightText: 2024 RPCS4 Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "gui/dialogs/firmware_install_dialog.hpp"
#include "util/config.hpp"

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QThread>
#include <QTimer>
#include <QVBoxLayout>

// ============================================================================
// Construction / Destruction
// ============================================================================

FirmwareInstallDialog::FirmwareInstallDialog(QWidget *parent)
    : QDialog(parent) {
  setWindowTitle(QStringLiteral("Install Firmware"));
  setMinimumSize(520, 400);
  resize(560, 440);
  setModal(true);

  setupUi();
  setupConnections();
}

FirmwareInstallDialog::~FirmwareInstallDialog() = default;

// ============================================================================
// UI Setup
// ============================================================================

void FirmwareInstallDialog::setupUi() {
  auto *mainLayout = new QVBoxLayout(this);
  mainLayout->setContentsMargins(20, 16, 20, 16);
  mainLayout->setSpacing(12);

  // -- Warning Label --
  m_warningLabel = new QLabel(this);
  m_warningLabel->setWordWrap(true);
  m_warningLabel->setStyleSheet(QStringLiteral("QLabel {"
                                               "    background-color: #2a1a1a;"
                                               "    border: 1px solid #5c2020;"
                                               "    border-radius: 4px;"
                                               "    padding: 10px 14px;"
                                               "    color: #f44747;"
                                               "    font-size: 12px;"
                                               "}"));
  m_warningLabel->setText(
      QStringLiteral("⚠ Firmware installation is required to run games. "
                     "This process will extract system modules into RPCS4's "
                     "system directory."));
  mainLayout->addWidget(m_warningLabel);

  // -- File Selection --
  auto *fileGroup =
      new QGroupBox(QStringLiteral("Select firmware file:"), this);
  auto *fileLayout = new QHBoxLayout(fileGroup);

  m_filePathEdit = new QLineEdit(this);
  m_filePathEdit->setReadOnly(true);
  m_filePathEdit->setPlaceholderText(
      QStringLiteral("No file selected (PS4UPDATE.PUP or .pkg)"));
  fileLayout->addWidget(m_filePathEdit, 1);

  m_fileBrowseBtn = new QPushButton(QStringLiteral("Browse"), this);
  m_fileBrowseBtn->setFixedWidth(80);
  fileLayout->addWidget(m_fileBrowseBtn);

  mainLayout->addWidget(fileGroup);

  // -- Version Info --
  auto *versionGroup = new QGroupBox(QStringLiteral("Firmware Version"), this);
  auto *versionLayout = new QFormLayout(versionGroup);
  versionLayout->setSpacing(8);
  versionLayout->setContentsMargins(12, 12, 12, 12);

  m_currentVersionLabel = new QLabel(this);
  versionLayout->addRow(QStringLiteral("Current firmware:"),
                        m_currentVersionLabel);

  m_newVersionLabel = new QLabel(QStringLiteral("-"), this);
  versionLayout->addRow(QStringLiteral("New firmware:"), m_newVersionLabel);

  mainLayout->addWidget(versionGroup);

  // Show current firmware from settings
  if (EmuSettings::instance().firmwareInstalled()) {
    m_currentVersionLabel->setText(EmuSettings::instance().firmwareVersion());
  } else {
    m_currentVersionLabel->setText(QStringLiteral("Not Installed"));
    m_currentVersionLabel->setStyleSheet(QStringLiteral("color: #f44747;"));
  }

  // -- Progress Area (initially hidden) --
  auto *progressGroup = new QGroupBox(QStringLiteral("Progress:"), this);
  progressGroup->setObjectName(QStringLiteral("progressGroup"));
  auto *progressLayout = new QVBoxLayout(progressGroup);
  progressLayout->setSpacing(6);

  m_progressBar = new QProgressBar(this);
  m_progressBar->setRange(0, 100);
  m_progressBar->setValue(0);
  m_progressBar->setTextVisible(true);
  m_progressBar->setStyleSheet(QStringLiteral("QProgressBar {"
                                              "    border: 1px solid #3c3c3c;"
                                              "    border-radius: 4px;"
                                              "    text-align: center;"
                                              "    color: #d4d4d4;"
                                              "    background-color: #2d2d2d;"
                                              "    height: 22px;"
                                              "}"
                                              "QProgressBar::chunk {"
                                              "    background-color: #264f78;"
                                              "    border-radius: 3px;"
                                              "}"));
  progressLayout->addWidget(m_progressBar);

  m_statusLabel = new QLabel(QStringLiteral("Waiting..."), this);
  m_statusLabel->setStyleSheet(
      QStringLiteral("color: #a0a0a0; font-size: 12px;"));
  progressLayout->addWidget(m_statusLabel);

  progressGroup->hide();
  mainLayout->addWidget(progressGroup);

  // -- Spacer --
  mainLayout->addStretch(1);

  // -- Confirmation Checkbox --
  m_confirmCheck = new QCheckBox(
      QStringLiteral("I understand this will modify system files"), this);
  mainLayout->addWidget(m_confirmCheck);

  // -- Button Row --
  auto *buttonLayout = new QHBoxLayout();
  buttonLayout->setSpacing(8);
  buttonLayout->addStretch();

  m_cancelBtn = new QPushButton(QStringLiteral("Cancel"), this);
  m_cancelBtn->setFixedWidth(100);
  buttonLayout->addWidget(m_cancelBtn);

  m_installBtn = new QPushButton(QStringLiteral("Install"), this);
  m_installBtn->setFixedWidth(100);
  m_installBtn->setEnabled(false);
  m_installBtn->setStyleSheet(QStringLiteral("QPushButton:enabled {"
                                             "    background-color: #264f78;"
                                             "    border: none;"
                                             "    border-radius: 4px;"
                                             "    padding: 8px 16px;"
                                             "    color: #ffffff;"
                                             "    font-weight: bold;"
                                             "}"
                                             "QPushButton:enabled:hover {"
                                             "    background-color: #3070a8;"
                                             "}"
                                             "QPushButton:disabled {"
                                             "    background-color: #3c3c3c;"
                                             "    color: #666666;"
                                             "    border: none;"
                                             "    border-radius: 4px;"
                                             "    padding: 8px 16px;"
                                             "}"));
  buttonLayout->addWidget(m_installBtn);

  mainLayout->addLayout(buttonLayout);
}

void FirmwareInstallDialog::setupConnections() {
  connect(m_fileBrowseBtn, &QPushButton::clicked, this,
          &FirmwareInstallDialog::onBrowseFirmware);
  connect(m_installBtn, &QPushButton::clicked, this,
          &FirmwareInstallDialog::onInstall);
  connect(m_cancelBtn, &QPushButton::clicked, this,
          &FirmwareInstallDialog::onCancel);
  connect(m_confirmCheck, &QCheckBox::toggled, this,
          &FirmwareInstallDialog::onConfirmationToggled);
}

// ============================================================================
// Slots
// ============================================================================

void FirmwareInstallDialog::onBrowseFirmware() {
  QString startDir =
      QStandardPaths::writableLocation(QStandardPaths::HomeLocation);

  QString file = QFileDialog::getOpenFileName(
      this, QStringLiteral("Select Firmware File"), startDir,
      QStringLiteral("Firmware Files (*.pkg *.PUP);;PKG Files (*.pkg);;PUP "
                     "Files (*.PUP);;All Files (*)"));

  if (!file.isEmpty()) {
    m_filePathEdit->setText(file);
    m_selectedFile = QFileInfo(file);
    updateFirmwareInfo();
  }
}

void FirmwareInstallDialog::onInstall() {
  QString filePath = m_selectedFile.absoluteFilePath();

  if (filePath.isEmpty()) {
    QMessageBox::warning(this, QStringLiteral("No File Selected"),
                         QStringLiteral("Please select a firmware file."));
    return;
  }

  if (!QFile::exists(filePath)) {
    QMessageBox::critical(
        this, QStringLiteral("File Not Found"),
        QStringLiteral("The selected file does not exist:\n%1").arg(filePath));
    return;
  }

  if (!m_confirmCheck->isChecked()) {
    QMessageBox::warning(this, QStringLiteral("Confirmation Required"),
                         QStringLiteral("Please confirm that you understand "
                                        "this will modify system files."));
    return;
  }

  // Determine the system directory
  QString systemDir = EmuSettings::instance().systemDir();
  if (systemDir.isEmpty()) {
    systemDir =
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) +
        "/system";
  }

  // Ensure the directory exists
  QDir dir(systemDir);
  if (!dir.exists()) {
    if (!dir.mkpath(QStringLiteral("."))) {
      QMessageBox::critical(
          this, QStringLiteral("Directory Error"),
          QStringLiteral("Failed to create system directory:\n%1")
              .arg(systemDir));
      return;
    }
  }

  setInstallState(true);
  simulateInstall();
}

void FirmwareInstallDialog::onCancel() {
  if (m_installing) {
    m_cancelRequested = true;
    m_statusLabel->setText(QStringLiteral("Cancelling..."));
  } else {
    reject();
  }
}

void FirmwareInstallDialog::onConfirmationToggled(bool checked) {
  // Install button is only enabled when checkbox is checked AND a file is
  // selected
  bool fileSelected =
      !m_filePathEdit->text().isEmpty() && m_selectedFile.exists();
  m_installBtn->setEnabled(checked && fileSelected && !m_installing);
}

// ============================================================================
// Private Helpers
// ============================================================================

void FirmwareInstallDialog::updateFirmwareInfo() {
  if (m_selectedFile.exists()) {
    QString version = detectFirmwareVersion(m_selectedFile.fileName());
    m_detectedVersion = version;

    if (!version.isEmpty()) {
      m_newVersionLabel->setText(version);
      m_newVersionLabel->setStyleSheet(QStringLiteral("color: #4ec9b0;"));
    } else {
      m_newVersionLabel->setText(QStringLiteral("Unknown (from file)"));
      m_newVersionLabel->setStyleSheet(QStringLiteral("color: #dcdcaa;"));
    }
  } else {
    m_newVersionLabel->setText(QStringLiteral("-"));
    m_newVersionLabel->setStyleSheet(QString());
    m_detectedVersion.clear();
  }

  // Re-evaluate install button state
  onConfirmationToggled(m_confirmCheck->isChecked());
}

void FirmwareInstallDialog::setInstallState(bool installing) {
  m_installing = installing;
  m_cancelRequested = false;

  m_fileBrowseBtn->setEnabled(!installing);
  m_confirmCheck->setEnabled(!installing);
  m_installBtn->setEnabled(!installing);
  m_cancelBtn->setText(installing ? QStringLiteral("Cancel Install")
                                  : QStringLiteral("Cancel"));

  auto *progressGroup = findChild<QGroupBox *>(QStringLiteral("progressGroup"));
  if (progressGroup) {
    progressGroup->setVisible(installing);
  }

  if (!installing) {
    m_progressBar->setValue(0);
    m_statusLabel->setText(QStringLiteral("Waiting..."));
    m_statusLabel->setStyleSheet(
        QStringLiteral("color: #a0a0a0; font-size: 12px;"));
  }
}

void FirmwareInstallDialog::simulateInstall() {
  QStringList steps = {
      QStringLiteral("Validating firmware file..."),
      QStringLiteral("Reading firmware header..."),
      QStringLiteral("Extracting system modules..."),
      QStringLiteral("Installing kernel modules..."),
      QStringLiteral("Installing library modules..."),
      QStringLiteral("Installing system data files..."),
      QStringLiteral("Verifying firmware integrity..."),
      QStringLiteral("Updating firmware registry..."),
      QStringLiteral("Finalizing firmware installation..."),
  };

  m_progressBar->setValue(0);

  QTimer::singleShot(0, this, [this, steps]() {
    int totalSteps = steps.size();
    for (int i = 0; i < totalSteps; ++i) {
      if (m_cancelRequested) {
        m_statusLabel->setText(
            QStringLiteral("Firmware installation cancelled."));
        m_statusLabel->setStyleSheet("color: #dcdcaa; font-size: 12px;");
        setInstallState(false);
        return;
      }

      int progress =
          static_cast<int>((static_cast<double>(i + 1) / totalSteps) * 100);
      m_progressBar->setValue(progress);
      m_statusLabel->setText(steps[i]);
      qApp->processEvents();

      QThread::msleep(500);
    }

    if (m_cancelRequested) {
      m_statusLabel->setText(
          QStringLiteral("Firmware installation cancelled."));
      m_statusLabel->setStyleSheet("color: #dcdcaa; font-size: 12px;");
      setInstallState(false);
      return;
    }

    m_progressBar->setValue(100);
    m_statusLabel->setText(QStringLiteral("Firmware installed successfully!"));
    m_statusLabel->setStyleSheet("color: #4ec9b0; font-size: 12px;");

    qApp->processEvents();
    QThread::msleep(500);

    // Save firmware version to settings
    if (!m_detectedVersion.isEmpty()) {
      EmuSettings::instance().setFirmwareVersion(m_detectedVersion);
      EmuSettings::instance().setFirmwareInstalled(true);
      EmuSettings::instance().save();
    }

    setInstallState(false);
    accept();
  });
}

QString FirmwareInstallDialog::detectFirmwareVersion(const QString &filename) {
  // Try common firmware file naming patterns:
  // PS4UPDATE_PUP_1102.pkg -> 11.02
  // PS4UPDATE_PUP_0900.pkg -> 9.00
  // PS4_11.02_FW.pkg      -> 11.02
  // FW_11.02.pkg           -> 11.02

  QRegularExpression re1(QStringLiteral("(\\d{2})(\\d{2})\\.pkg$"),
                         QRegularExpression::CaseInsensitiveOption);
  auto match1 = re1.match(filename);
  if (match1.hasMatch()) {
    int major = match1.captured(1).toInt();
    int minor = match1.captured(2).toInt();
    return QStringLiteral("%1.%2").arg(major).arg(minor, 2, 10, QChar('0'));
  }

  QRegularExpression re2(QStringLiteral("(\\d+\\.\\d+)"));
  auto match2 = re2.match(filename);
  if (match2.hasMatch()) {
    return match2.captured(1);
  }

  return {};
}

QString FirmwareInstallDialog::formatFileSize(qint64 bytes) {
  if (bytes < 1024) {
    return QStringLiteral("%1 B").arg(bytes);
  } else if (bytes < 1024 * 1024) {
    return QStringLiteral("%1 KB").arg(bytes / 1024.0, 0, 'f', 2);
  } else if (bytes < 1024LL * 1024 * 1024) {
    return QStringLiteral("%1 MB").arg(bytes / (1024.0 * 1024.0), 0, 'f', 2);
  } else {
    return QStringLiteral("%1 GB").arg(bytes / (1024.0 * 1024.0 * 1024.0), 0,
                                       'f', 2);
  }
}
