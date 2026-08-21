// SPDX-FileCopyrightText: 2024 RPCS4 Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "gui/dialogs/about_dialog.hpp"

#include <QApplication>
#include <QDesktopServices>
#include <QFrame>
#include <QPixmap>
#include <QStyle>
#include <QUrl>

// ============================================================================
// Construction / Destruction
// ============================================================================

AboutDialog::AboutDialog(QWidget *parent) : QDialog(parent) {
  setWindowTitle(QStringLiteral("About RPCS4"));
  setFixedSize(440, 520);
  setModal(true);

  setupUi();
  setupConnections();
}

AboutDialog::~AboutDialog() = default;

// ============================================================================
// UI Setup
// ============================================================================

void AboutDialog::setupUi() {
  auto *mainLayout = new QVBoxLayout(this);
  mainLayout->setContentsMargins(32, 24, 32, 24);
  mainLayout->setSpacing(8);
  mainLayout->setAlignment(Qt::AlignTop | Qt::AlignHCenter);

  // -- Application Icon --
  auto *iconLabel = new QLabel(this);
  iconLabel->setAlignment(Qt::AlignCenter);

  QIcon appIcon;
  appIcon.addFile(QStringLiteral(":/icons/app.png"));
  if (appIcon.isNull()) {
    appIcon = style()->standardIcon(QStyle::SP_ComputerIcon);
  }
  QPixmap iconPixmap = appIcon.pixmap(96, 96);
  iconLabel->setPixmap(iconPixmap);
  mainLayout->addWidget(iconLabel);

  mainLayout->addSpacing(8);

  // -- Application Name --
  auto *nameLabel = new QLabel(QStringLiteral("RPCS4"), this);
  nameLabel->setAlignment(Qt::AlignCenter);
  nameLabel->setStyleSheet(QStringLiteral("font-size: 28px;"
                                          "font-weight: bold;"
                                          "letter-spacing: 6px;"
                                          "color: #e0e0e0;"));
  mainLayout->addWidget(nameLabel);

  // -- Subtitle --
  auto *subtitleLabel =
      new QLabel(QStringLiteral("PlayStation 4 Emulator"), this);
  subtitleLabel->setAlignment(Qt::AlignCenter);
  subtitleLabel->setStyleSheet(QStringLiteral("font-size: 14px;"
                                              "color: #a0a0a0;"));
  mainLayout->addWidget(subtitleLabel);

  mainLayout->addSpacing(12);

  // -- Version / Build Info --
  QString qtVersion = QString::number(QT_VERSION_MAJOR) + "." +
                      QString::number(QT_VERSION_MINOR) + "." +
                      QString::number(QT_VERSION_PATCH);

  QString versionInfo = QStringLiteral("Version v20260820 (alpha)<br>"
                                       "Built with Qt %1<br>"
                                       "Using Vulkan renderer")
                            .arg(qtVersion);

  auto *versionLabel = new QLabel(versionInfo, this);
  versionLabel->setAlignment(Qt::AlignCenter);
  versionLabel->setStyleSheet(QStringLiteral("font-size: 12px;"
                                             "color: #888888;"
                                             "line-height: 1.6;"));
  mainLayout->addWidget(versionLabel);

  mainLayout->addSpacing(12);

  // -- Separator --
  auto *separator1 = new QFrame(this);
  separator1->setFrameShape(QFrame::HLine);
  separator1->setFrameShadow(QFrame::Sunken);
  separator1->setStyleSheet(QStringLiteral("color: #3c3c3c;"));
  mainLayout->addWidget(separator1);

  mainLayout->addSpacing(8);

  // -- Description --
  auto *descLabel =
      new QLabel(QStringLiteral("An open-source PS4 emulator for<br>"
                                "Windows, macOS, and Linux.<br><br>"
                                "Based on ChonkyStation4 emulation core."),
                 this);
  descLabel->setAlignment(Qt::AlignCenter);
  descLabel->setWordWrap(true);
  descLabel->setStyleSheet(QStringLiteral("font-size: 12px;"
                                          "color: #c0c0c0;"
                                          "line-height: 1.6;"));
  mainLayout->addWidget(descLabel);

  mainLayout->addSpacing(8);

  // -- Separator --
  auto *separator2 = new QFrame(this);
  separator2->setFrameShape(QFrame::HLine);
  separator2->setFrameShadow(QFrame::Sunken);
  separator2->setStyleSheet(QStringLiteral("color: #3c3c3c;"));
  mainLayout->addWidget(separator2);

  mainLayout->addSpacing(12);

  // -- Link Buttons --
  auto *buttonLayout = new QHBoxLayout();
  buttonLayout->setSpacing(12);

  auto *githubBtn = new QPushButton(QStringLiteral("GitHub Repository"), this);
  githubBtn->setCursor(Qt::PointingHandCursor);
  githubBtn->setStyleSheet(QStringLiteral("QPushButton {"
                                          "    background-color: transparent;"
                                          "    border: 1px solid #555555;"
                                          "    border-radius: 4px;"
                                          "    padding: 8px 20px;"
                                          "    color: #569cd6;"
                                          "    font-size: 12px;"
                                          "}"
                                          "QPushButton:hover {"
                                          "    border-color: #569cd6;"
                                          "    background-color: #1a2a3a;"
                                          "}"
                                          "QPushButton:pressed {"
                                          "    background-color: #264f78;"
                                          "}"));
  githubBtn->setObjectName(QStringLiteral("githubBtn"));

  auto *updateBtn = new QPushButton(QStringLiteral("Check for Updates"), this);
  updateBtn->setCursor(Qt::PointingHandCursor);
  updateBtn->setStyleSheet(QStringLiteral("QPushButton {"
                                          "    background-color: transparent;"
                                          "    border: 1px solid #555555;"
                                          "    border-radius: 4px;"
                                          "    padding: 8px 20px;"
                                          "    color: #dcdcaa;"
                                          "    font-size: 12px;"
                                          "}"
                                          "QPushButton:hover {"
                                          "    border-color: #dcdcaa;"
                                          "    background-color: #2a2a1a;"
                                          "}"
                                          "QPushButton:pressed {"
                                          "    background-color: #4a4a28;"
                                          "}"));
  updateBtn->setObjectName(QStringLiteral("updateBtn"));

  buttonLayout->addWidget(githubBtn);
  buttonLayout->addWidget(updateBtn);
  mainLayout->addLayout(buttonLayout);

  // -- Spacer to push OK to bottom --
  mainLayout->addSpacing(8);

  // -- OK Button --
  auto *okBtn = new QPushButton(QStringLiteral("OK"), this);
  okBtn->setFixedWidth(100);
  okBtn->setDefault(true);
  okBtn->setStyleSheet(QStringLiteral("QPushButton {"
                                      "    background-color: #264f78;"
                                      "    border: none;"
                                      "    border-radius: 4px;"
                                      "    padding: 8px 20px;"
                                      "    color: #ffffff;"
                                      "    font-size: 13px;"
                                      "    font-weight: bold;"
                                      "}"
                                      "QPushButton:hover {"
                                      "    background-color: #3070a8;"
                                      "}"
                                      "QPushButton:pressed {"
                                      "    background-color: #1a3a58;"
                                      "}"));
  okBtn->setObjectName(QStringLiteral("okBtn"));

  auto *okBtnLayout = new QHBoxLayout();
  okBtnLayout->addStretch();
  okBtnLayout->addWidget(okBtn);
  okBtnLayout->addStretch();
  mainLayout->addLayout(okBtnLayout);

  // Connect OK to close
  connect(okBtn, &QPushButton::clicked, this, &QDialog::accept);
  connect(githubBtn, &QPushButton::clicked, this, &AboutDialog::onOpenGitHub);
  connect(updateBtn, &QPushButton::clicked, this,
          &AboutDialog::onCheckForUpdates);
}

void AboutDialog::setupConnections() {
  // Connections are made in setupUi for simplicity
}

// ============================================================================
// Slots
// ============================================================================

void AboutDialog::onOpenGitHub() {
  QDesktopServices::openUrl(
      QUrl(QStringLiteral("https://github.com/RPCS4/rpcs4")));
}

void AboutDialog::onCheckForUpdates() {
  QDesktopServices::openUrl(
      QUrl(QStringLiteral("https://github.com/RPCS4/rpcs4/releases")));
}
