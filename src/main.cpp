// SPDX-FileCopyrightText: 2024 RPCS4 Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include <QApplication>
#include <QSurfaceFormat>
#include "gui/main_window.hpp"

int main(int argc, char* argv[]) {
    // Configure OpenGL surface format for Vulkan compatibility
    // Qt needs this to be set before QApplication is created
    QSurfaceFormat surfaceFormat;
    surfaceFormat.setVersion(4, 6);
    surfaceFormat.setProfile(QSurfaceFormat::VulkanProfile);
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

    MainWindow window;
    window.show();

    return app.exec();
}
