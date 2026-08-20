// SPDX-FileCopyrightText: 2024 RPCS4 Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "Emulator.hpp"

#include <PlayStation4.hpp>
#include <Configuration.hpp>
#include <OS/UserManagement.hpp>

#include <QDir>
#include <QMutexLocker>
#include <QMetaObject>
#include <atomic>
#include <filesystem>

// ============================================================================
// Singleton
// ============================================================================

EmulatorController& EmulatorController::instance() {
    static EmulatorController inst;
    return inst;
}

EmulatorController::EmulatorController() : QObject(nullptr) {
    // Parentless QObject - lives for the entire application lifetime
}

EmulatorController::~EmulatorController() {
    // Ensure emulation is stopped before destruction
    if (m_running.load(std::memory_order_relaxed)) {
        m_stopRequested.store(true, std::memory_order_relaxed);
        if (m_emu_thread.joinable()) {
            m_emu_thread.join();
        }
    }
}

// ============================================================================
// State queries
// ============================================================================

bool EmulatorController::isRunning() const {
    return m_running.load(std::memory_order_relaxed);
}

// ============================================================================
// Control
// ============================================================================

bool EmulatorController::bootGame(const QString& path) {
    if (m_running.load(std::memory_order_acquire)) {
        emit logMessage(QStringLiteral("Cannot boot: emulation is already running"), 4);
        return false;
    }

    const std::string game_path = path.toStdString();

    // Derive a title name from the path for display purposes
    QString display_title;
    QString display_serial;
    std::filesystem::path fs_path(game_path);

    if (std::filesystem::is_directory(fs_path)) {
        display_title = QString::fromStdString(fs_path.filename().string());
    } else {
        display_title = QString::fromStdString(fs_path.stem().string());
    }

    // Update current game info
    {
        QMutexLocker locker(&m_mutex);
        m_currentGame = display_title;
        m_currentSerial = display_serial;
    }

    // Reset performance counters
    m_fps.store(0.0, std::memory_order_relaxed);
    m_frameTime.store(0.0, std::memory_order_relaxed);
    m_cpuUsage.store(0.0, std::memory_order_relaxed);
    m_gpuUsage.store(0.0, std::memory_order_relaxed);
    m_vramUsage.store(0.0, std::memory_order_relaxed);

    // Reset control flags
    m_stopRequested.store(false, std::memory_order_relaxed);
    m_paused.store(false, std::memory_order_relaxed);
    m_running.store(true, std::memory_order_release);

    emit runningChanged(true);
    emit statusUpdate(QStringLiteral("Starting %1...").arg(display_title));

    // Launch emulation on a separate thread
    m_emu_thread = std::thread([this, game_path]() {
        emulationThread(QString::fromStdString(game_path));
    });

    return true;
}

void EmulatorController::stop() {
    if (!m_running.load(std::memory_order_relaxed)) {
        return;
    }

    m_stopRequested.store(true, std::memory_order_relaxed);
    emit statusUpdate(QStringLiteral("Stopping emulation..."));

    // Wait for the emulation thread to finish
    if (m_emu_thread.joinable()) {
        m_emu_thread.join();
    }
}

void EmulatorController::pause() {
    m_paused.store(true, std::memory_order_relaxed);
    emit statusUpdate(QStringLiteral("Emulation paused"));
}

void EmulatorController::resume() {
    m_paused.store(false, std::memory_order_relaxed);
    emit statusUpdate(QStringLiteral("Emulation resumed"));
}

// ============================================================================
// Performance metrics
// ============================================================================

double EmulatorController::fps() const {
    return m_fps.load(std::memory_order_relaxed);
}

double EmulatorController::frameTime() const {
    return m_frameTime.load(std::memory_order_relaxed);
}

double EmulatorController::cpuUsage() const {
    return m_cpuUsage.load(std::memory_order_relaxed);
}

double EmulatorController::gpuUsage() const {
    return m_gpuUsage.load(std::memory_order_relaxed);
}

double EmulatorController::vramUsage() const {
    return m_vramUsage.load(std::memory_order_relaxed);
}

QString EmulatorController::currentGame() const {
    QMutexLocker locker(&m_mutex);
    return m_currentGame;
}

QString EmulatorController::currentSerial() const {
    QMutexLocker locker(&m_mutex);
    return m_currentSerial;
}

// ============================================================================
// Emulation thread entry point
// ============================================================================

void EmulatorController::emulationThread(const QString& path) {
    try {
        // ---------------------------------------------------------------
        // Initialize the PS4 user management system
        // ---------------------------------------------------------------
        PS4::OS::User::init();

        // Create the default user if it does not exist
        if (!PS4::OS::User::exists(1)) {
            PS4::OS::User::createNew("RPCS4");
        }

        // Login the default user
        if (!PS4::OS::User::login(1)) {
            emit gameCrashed(QStringLiteral("Failed to login user. User ID 1 does not exist."));
            m_running.store(false, std::memory_order_release);
            emit runningChanged(false);
            emit gameStopped();
            return;
        }

        // ---------------------------------------------------------------
        // Apply configuration to the core's inline config variables
        // ---------------------------------------------------------------
        // The core uses inline variables in Configuration.hpp, so we set
        // them directly here. In the future, the core should be refactored
        // to accept a config struct, but for now this is the bridge.

        // System paths are read from EmuSettings (QSettings) via a helper.
        // Since we cannot include Qt headers in the core (it's a static lib
        // without Qt), we read them here and pass them to the core.
        // For now, use the default paths. The GUI will call setSystemDir etc.
        // before bootGame to ensure paths are set.
        //
        // Note: PS4::Configuration::system_dir_path etc. are set by the
        // caller (GUI) before invoking bootGame().

        // ---------------------------------------------------------------
        // Notify that the game has started
        // ---------------------------------------------------------------
        QString title, serial;
        {
            QMutexLocker locker(&m_mutex);
            title = m_currentGame;
            serial = m_currentSerial;
        }

        // Use QMetaObject::invokeMethod to emit signals on the main thread
        QMetaObject::invokeMethod(this, [this, title, serial]() {
            emit gameStarted(title, serial);
        }, Qt::QueuedConnection);

        QMetaObject::invokeMethod(this, [this, title]() {
            emit statusUpdate(QStringLiteral("Running: %1").arg(title));
        }, Qt::QueuedConnection);

        // ---------------------------------------------------------------
        // Run the emulation core
        // ---------------------------------------------------------------
        // PS4::loadAndRun is a blocking call that runs the game's main loop.
        // It will return when the game exits or crashes.

        std::filesystem::path game_path(path.toStdString());
        PS4::loadAndRun(game_path);

    } catch (const std::runtime_error& e) {
        // The core throws std::runtime_error on fatal errors
        QString error_msg = QString::fromUtf8(e.what());
        QMetaObject::invokeMethod(this, [this, error_msg]() {
            emit gameCrashed(error_msg);
        }, Qt::QueuedConnection);

    } catch (const std::exception& e) {
        QString error_msg = QString::fromUtf8(e.what());
        QMetaObject::invokeMethod(this, [this, error_msg]() {
            emit gameCrashed(error_msg);
        }, Qt::QueuedConnection);

    } catch (...) {
        QMetaObject::invokeMethod(this, [this]() {
            emit gameCrashed(QStringLiteral("Unknown fatal error occurred during emulation."));
        }, Qt::QueuedConnection);
    }

    // ---------------------------------------------------------------
    // Cleanup after emulation ends
    // ---------------------------------------------------------------
    m_running.store(false, std::memory_order_release);

    QMetaObject::invokeMethod(this, [this]() {
        emit runningChanged(false);
        emit gameStopped();
        emit statusUpdate(QStringLiteral("Emulation stopped"));
    }, Qt::QueuedConnection);
}
