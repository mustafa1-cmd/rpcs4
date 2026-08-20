// SPDX-FileCopyrightText: 2024 RPCS4 Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QString>
#include <QMutex>
#include <atomic>
#include <thread>

// ============================================================================
// EmulatorController - QObject bridge between the Qt6 GUI and the PS4 core
// ============================================================================
//
// The core emulation engine (PS4::loadAndRun) runs on its own thread and
// uses its own threading system internally. This class provides a Qt-friendly
// interface with signals for asynchronous notification.
//
// Usage:
//   auto& emu = EmulatorController::instance();
//   connect(&emu, &EmulatorController::gameStarted, ...);
//   emu.bootGame("/path/to/game");
//
// Thread safety:
//   - bootGame() and stop() may be called from any thread.
//   - All atomic metrics (fps, frameTime, etc.) can be read from any thread.
//   - currentGame/currentSerial are protected by m_mutex.
// ============================================================================

class EmulatorController : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool running READ isRunning NOTIFY runningChanged)

public:
    static EmulatorController& instance();

    // ------------------------------------------------------------------------
    // State queries
    // ------------------------------------------------------------------------

    bool isRunning() const;

    // ------------------------------------------------------------------------
    // Control
    // ------------------------------------------------------------------------

    // Start a game. Returns false if emulation is already running.
    // The path can be an .elf/.self file or a game directory.
    bool bootGame(const QString& path);

    // Request the emulation to stop. This is cooperative - the emulation
    // loop will check the stop flag and exit cleanly.
    void stop();

    // Pause/resume are placeholder stubs for future implementation.
    void pause();
    void resume();

    // ------------------------------------------------------------------------
    // Performance metrics (atomic reads, safe from any thread)
    // ------------------------------------------------------------------------

    double fps() const;
    double frameTime() const;
    double cpuUsage() const;
    double gpuUsage() const;
    double vramUsage() const;

    // Current game identity (protected by mutex)
    QString currentGame() const;
    QString currentSerial() const;

signals:
    void runningChanged(bool running);
    void gameStarted(const QString& title, const QString& serial);
    void gameStopped();
    void gameCrashed(const QString& error);
    void statusUpdate(const QString& message);
    void performanceUpdate(double fps, double frameTime, double cpu, double gpu, double vram);
    // Log message from the emulation core.
    // level: 0=trace, 1=debug, 2=info, 3=warn, 4=error
    void logMessage(const QString& message, int level);

private:
    EmulatorController();
    ~EmulatorController() override;

    // Non-copyable, non-movable (QObject singleton)
    EmulatorController(const EmulatorController&) = delete;
    EmulatorController& operator=(const EmulatorController&) = delete;

    void emulationThread(const QString& path);

    std::atomic<bool> m_running{false};
    std::atomic<bool> m_paused{false};
    std::atomic<bool> m_stopRequested{false};
    std::thread m_emu_thread;
    mutable QMutex m_mutex;

    // Performance counters
    std::atomic<double> m_fps{0.0};
    std::atomic<double> m_frameTime{0.0};
    std::atomic<double> m_cpuUsage{0.0};
    std::atomic<double> m_gpuUsage{0.0};
    std::atomic<double> m_vramUsage{0.0};

    // Current game identity
    QString m_currentGame;
    QString m_currentSerial;
};
