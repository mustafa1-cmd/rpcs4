// SPDX-FileCopyrightText: 2024 RPCS4 Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "gui/dialogs/pkg_install_dialog.hpp"
#include "util/config.hpp"

#include <QApplication>
#include <QDataStream>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfoList>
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

PkgInstallDialog::PkgInstallDialog(QWidget *parent) : QDialog(parent) {
  setWindowTitle(QStringLiteral("Install Package (.pkg)"));
  setMinimumSize(560, 420);
  resize(620, 480);
  setModal(true);

  m_pkgInfo.valid = false;

  setupUi();
  setupConnections();

  // Set default install directory from settings
  m_installDirEdit->setText(EmuSettings::instance().gameInstallDir());
}

PkgInstallDialog::~PkgInstallDialog() = default;

// ============================================================================
// UI Setup
// ============================================================================

void PkgInstallDialog::setupUi() {
  auto *mainLayout = new QVBoxLayout(this);
  mainLayout->setContentsMargins(20, 16, 20, 16);
  mainLayout->setSpacing(12);

  // -- File Selection Group --
  auto *fileGroup =
      new QGroupBox(QStringLiteral("Select .pkg file(s) to install:"), this);
  auto *fileLayout = new QHBoxLayout(fileGroup);

  m_filePathEdit = new QLineEdit(this);
  m_filePathEdit->setReadOnly(true);
  m_filePathEdit->setPlaceholderText(QStringLiteral("No file selected"));
  fileLayout->addWidget(m_filePathEdit, 1);

  m_fileBrowseBtn = new QPushButton(QStringLiteral("Browse"), this);
  m_fileBrowseBtn->setFixedWidth(80);
  fileLayout->addWidget(m_fileBrowseBtn);

  mainLayout->addWidget(fileGroup);

  // -- Install Directory Group --
  auto *dirGroup = new QGroupBox(QStringLiteral("Install to:"), this);
  auto *dirLayout = new QHBoxLayout(dirGroup);

  m_installDirEdit = new QLineEdit(this);
  m_installDirEdit->setPlaceholderText(
      QStringLiteral("Select install directory"));
  dirLayout->addWidget(m_installDirEdit, 1);

  auto *dirBrowseBtn = new QPushButton(QStringLiteral("Browse"), this);
  dirBrowseBtn->setFixedWidth(80);
  dirBrowseBtn->setObjectName(QStringLiteral("dirBrowseBtn"));
  dirLayout->addWidget(dirBrowseBtn);

  mainLayout->addWidget(dirGroup);

  // -- File Info Group --
  auto *infoGroup = new QGroupBox(QStringLiteral("Package Info"), this);
  auto *infoLayout = new QFormLayout(infoGroup);
  infoLayout->setSpacing(8);
  infoLayout->setContentsMargins(12, 12, 12, 12);

  m_fileNameLabel = new QLabel(QStringLiteral("-"), this);
  m_fileNameLabel->setWordWrap(true);
  m_fileNameLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
  infoLayout->addRow(QStringLiteral("File:"), m_fileNameLabel);

  m_fileSizeLabel = new QLabel(QStringLiteral("-"), this);
  infoLayout->addRow(QStringLiteral("Size:"), m_fileSizeLabel);

  m_fileTypeLabel = new QLabel(QStringLiteral("-"), this);
  infoLayout->addRow(QStringLiteral("Type:"), m_fileTypeLabel);

  mainLayout->addWidget(infoGroup);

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

  // Initially hide progress
  progressGroup->hide();

  mainLayout->addWidget(progressGroup);

  // -- Spacer --
  mainLayout->addStretch(1);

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

  // Connect dir browse button
  connect(dirBrowseBtn, &QPushButton::clicked, this,
          &PkgInstallDialog::onBrowseInstallDir);
}

void PkgInstallDialog::setupConnections() {
  connect(m_fileBrowseBtn, &QPushButton::clicked, this,
          &PkgInstallDialog::onBrowsePkgFile);
  connect(m_installBtn, &QPushButton::clicked, this,
          &PkgInstallDialog::onInstall);
  connect(m_cancelBtn, &QPushButton::clicked, this,
          &PkgInstallDialog::onCancel);
}

// ============================================================================
// Slots
// ============================================================================

void PkgInstallDialog::onBrowsePkgFile() {
  QString startDir = EmuSettings::instance().gameInstallDir();
  if (startDir.isEmpty()) {
    startDir = QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
  }

  QStringList files = QFileDialog::getOpenFileNames(
      this, QStringLiteral("Select PKG File(s)"), startDir,
      QStringLiteral("PKG Files (*.pkg);;All Files (*)"));

  if (files.isEmpty()) {
    return;
  }

  // Show first file in the path edit, note if multiple selected
  if (files.size() == 1) {
    m_filePathEdit->setText(files.first());
    m_selectedFile = QFileInfo(files.first());
  } else {
    m_filePathEdit->setText(QStringLiteral("%1 (+ %2 more files)")
                                .arg(files.first())
                                .arg(files.size() - 1));
    m_selectedFile = QFileInfo(files.first());
  }

  updateFileInfo();
}

void PkgInstallDialog::onBrowseInstallDir() {
  QString currentDir = m_installDirEdit->text();
  if (currentDir.isEmpty()) {
    currentDir = QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
  }

  QString dir = QFileDialog::getExistingDirectory(
      this, QStringLiteral("Select Install Directory"), currentDir,
      QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);

  if (!dir.isEmpty()) {
    m_installDirEdit->setText(dir);
  }
}

void PkgInstallDialog::onInstall() {
  QString filePath = m_selectedFile.absoluteFilePath();
  QString installDir = m_installDirEdit->text();

  // Validate inputs
  if (filePath.isEmpty()) {
    QMessageBox::warning(
        this, QStringLiteral("No File Selected"),
        QStringLiteral("Please select a .pkg file to install."));
    return;
  }

  if (!QFile::exists(filePath)) {
    QMessageBox::critical(
        this, QStringLiteral("File Not Found"),
        QStringLiteral("The selected file does not exist:\n%1").arg(filePath));
    return;
  }

  if (installDir.isEmpty()) {
    QMessageBox::warning(this, QStringLiteral("No Install Directory"),
                         QStringLiteral("Please select an install directory."));
    return;
  }

  // Ensure install directory exists
  QDir dir(installDir);
  if (!dir.exists()) {
    if (!dir.mkpath(QStringLiteral("."))) {
      QMessageBox::critical(
          this, QStringLiteral("Directory Error"),
          QStringLiteral("Failed to create install directory:\n%1")
              .arg(installDir));
      return;
    }
  }

  // Read PKG header for title ID
  auto headerInfo = readPkgHeader(filePath);
  QString titleId =
      headerInfo.valid ? headerInfo.titleId : m_selectedFile.completeBaseName();

  // Create game directory
  QString gameDir = installDir + "/" + titleId;
  QDir gameDirObj(gameDir);
  if (!gameDirObj.exists()) {
    if (!gameDirObj.mkpath(QStringLiteral("."))) {
      QMessageBox::critical(
          this, QStringLiteral("Directory Error"),
          QStringLiteral("Failed to create game directory:\n%1").arg(gameDir));
      return;
    }
  }

  // Start simulated installation
  setInstallState(true);
  simulateInstall();
}

void PkgInstallDialog::onCancel() {
  if (m_installing) {
    m_cancelRequested = true;
    m_statusLabel->setText(QStringLiteral("Cancelling..."));
  } else {
    reject();
  }
}

void PkgInstallDialog::onFileSelectionChanged() { updateFileInfo(); }

// ============================================================================
// Private Helpers
// ============================================================================

void PkgInstallDialog::updateFileInfo() {
  if (m_selectedFile.exists()) {
    m_fileNameLabel->setText(m_selectedFile.fileName());
    m_fileSizeLabel->setText(formatFileSize(m_selectedFile.size()));

    auto headerInfo = readPkgHeader(m_selectedFile.absoluteFilePath());
    m_pkgInfo = headerInfo;

    if (headerInfo.valid) {
      m_fileTypeLabel->setText(headerInfo.type);
    } else {
      m_fileTypeLabel->setText(QStringLiteral("Unknown PKG"));
    }

    m_installBtn->setEnabled(true);
  } else {
    m_fileNameLabel->setText(QStringLiteral("-"));
    m_fileSizeLabel->setText(QStringLiteral("-"));
    m_fileTypeLabel->setText(QStringLiteral("-"));
    m_installBtn->setEnabled(false);
  }
}

void PkgInstallDialog::setInstallState(bool installing) {
  m_installing = installing;
  m_cancelRequested = false;

  m_fileBrowseBtn->setEnabled(!installing);
  m_installDirEdit->setEnabled(!installing);
  findChild<QPushButton *>(QStringLiteral("dirBrowseBtn"))
      ->setEnabled(!installing);
  m_installBtn->setEnabled(!installing);
  m_cancelBtn->setText(installing ? QStringLiteral("Cancel Install")
                                  : QStringLiteral("Cancel"));

  // Show/hide progress group
  auto *progressGroup = findChild<QGroupBox *>(QStringLiteral("progressGroup"));
  if (progressGroup) {
    progressGroup->setVisible(installing);
  }

  if (!installing) {
    m_progressBar->setValue(0);
    m_statusLabel->setText(QStringLiteral("Waiting..."));
  }
}

void PkgInstallDialog::simulateInstall() {
  // Simulated installation with progress steps
  QStringList steps = {
      QStringLiteral("Validating PKG file..."),
      QStringLiteral("Reading package header..."),
      QStringLiteral("Extracting files..."),
      QStringLiteral("Installing game data..."),
      QStringLiteral("Creating sce_sys directory..."),
      QStringLiteral("Verifying installed files..."),
      QStringLiteral("Finalizing installation..."),
  };

  m_progressBar->setValue(0);

  QTimer::singleShot(0, this, [this, steps]() {
    int totalSteps = steps.size();
    for (int i = 0; i < totalSteps; ++i) {
      if (m_cancelRequested) {
        m_statusLabel->setText(QStringLiteral("Installation cancelled."));
        m_statusLabel->setStyleSheet("color: #dcdcaa; font-size: 12px;");
        setInstallState(false);
        return;
      }

      int progress =
          static_cast<int>((static_cast<double>(i + 1) / totalSteps) * 100);
      m_progressBar->setValue(progress);
      m_statusLabel->setText(steps[i]);
      qApp->processEvents();

      // Simulate work with a short delay
      QThread::msleep(400);
    }

    if (m_cancelRequested) {
      m_statusLabel->setText(QStringLiteral("Installation cancelled."));
      m_statusLabel->setStyleSheet("color: #dcdcaa; font-size: 12px;");
      setInstallState(false);
      return;
    }

    m_progressBar->setValue(100);
    m_statusLabel->setText(QStringLiteral("Installation complete!"));
    m_statusLabel->setStyleSheet("color: #4ec9b0; font-size: 12px;");

    qApp->processEvents();
    QThread::msleep(500);

    setInstallState(false);
    accept();
  });
}

PkgInstallDialog::PkgHeaderInfo
PkgInstallDialog::readPkgHeader(const QString &path) const {
  PkgHeaderInfo info{};
  info.valid = false;

  QFile file(path);
  if (!file.open(QIODevice::ReadOnly)) {
    return info;
  }

  // PKG files start with a magic number: 0x7F504B47 ("\x7FPKG")
  // The header is at least 0xC0 bytes long.
  // For now, we do a basic check and try to detect the type from the filename
  // since full PKG parsing is not yet implemented.

  QDataStream stream(&file);
  stream.setByteOrder(QDataStream::BigEndian);

  quint32 magic = 0;
  stream >> magic;

  if (magic != 0x7F504B47) {
    // Not a valid PKG file
    file.close();
    return info;
  }

  // Read some header fields for basic info
  // Offset 0x08: pkg_type (uint32)
  // We seek to a reasonable offset
  file.seek(0x08);
  quint32 pkgType = 0;
  stream >> pkgType;

  // Offset 0x10: content_id (36 bytes, null-terminated)
  file.seek(0x10);
  QByteArray contentId(36, '\0');
  file.read(contentId.data(), 36);

  // Generate a title ID from the content ID if available
  // Content ID format: UP0001-CUSA12345_00-... -> extract CUSA12345
  QString cid = QString::fromUtf8(contentId).trimmed();
  QRegularExpression re(QStringLiteral("(CUSA\\d{5})"));
  auto match = re.match(cid);
  if (match.hasMatch()) {
    info.titleId = match.captured(1);
  }

  // Determine type based on PKG type field
  switch (pkgType & 0xFF) {
  case 0x01:
    info.type = QStringLiteral("Game App");
    break;
  case 0x02:
    info.type = QStringLiteral("Game Patch");
    break;
  case 0x03:
    info.type = QStringLiteral("Game Add-on");
    break;
  case 0x04:
    info.type = QStringLiteral("Theme");
    break;
  case 0x06:
    info.type = QStringLiteral("License");
    break;
  case 0x08:
    info.type = QStringLiteral("Firmware Update");
    break;
  default:
    info.type = QStringLiteral("PKG Package (type 0x%1)")
                    .arg(pkgType & 0xFF, 2, 16, QChar('0'));
    break;
  }

  info.valid = true;
  file.close();
  return info;
}

QString PkgInstallDialog::formatFileSize(qint64 bytes) {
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
