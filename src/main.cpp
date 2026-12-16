// SPDX-FileCopyrightText: 2024 RPCS4 Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "gui/main_window.hpp"
#include "util/config.hpp"
#include <QApplication>
#include <QLocale>
#include <QSurfaceFormat>
#include <QTranslator>

int main(int argc, char *argv[]) {
  // Configure OpenGL surface format for Vulkan compatibility
  // Qt needs this to be set before QApplication is created
  QSurfaceFormat surfaceFormat;
  surfaceFormat.setVersion(4, 6);
  surfaceFormat.setProfile(QSurfaceFormat::CoreProfile);
  // Do NOT set renderable type to VulkanSurface here - Qt uses OpenGL
  // as the underlying surface for widgets, even when rendering with Vulkan.
  QSurfaceFormat::setDefaultFormat(surfaceFormat);

  // High-DPI scaling is enabled by default in Qt6
  QApplication app(argc, argv);

  app.setApplicationName(QStringLiteral("RPCS4"));
  app.setApplicationVersion(QStringLiteral("0.0.1"));
  app.setApplicationDisplayName(QStringLiteral("RPCS4"));
  app.setOrganizationName(QStringLiteral("RPCS4"));
  app.setOrganizationDomain(QStringLiteral("rpcs4.org"));

  // Load Arabic before constructing widgets so their initial text is translated.
  QTranslator translator;
  app.setLayoutDirection(Qt::LeftToRight);
  if (EmuSettings::instance().uiLanguage() == QStringLiteral("ar")) {
    if (translator.load(QStringLiteral(":/i18n/rpcs4_ar.qm"))) {
      app.installTranslator(&translator);
      app.setLayoutDirection(Qt::RightToLeft);
      QLocale::setDefault(QLocale(QLocale::Arabic, QLocale::Iraq));
    } else {
      qWarning("RPCS4 Arabic translation resource could not be loaded.");
    }
  }

  MainWindow window;
  window.show();

  return app.exec();
}
