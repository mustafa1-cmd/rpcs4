// SPDX-FileCopyrightText: 2024 RPCS4 Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QDialog>
#include <QPlainTextEdit>
#include <QCheckBox>
#include <QPushButton>
#include <QLabel>
#include <QStatusBar>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QToolBar>
#include <QAction>
#include <QScrollBar>
#include <QTimer>
#include <QTextCursor>
#include <QRegularExpression>

// ============================================================================
// LogWindow - Non-modal dialog for viewing emulator log output
// ============================================================================
//
// Displays real-time log messages from the EmulatorController. Supports
// filtering by log level, color-coded messages, auto-scroll, and a buffer
// limit of 10000 lines.
//
// Usage:
//   auto* logWin = new LogWindow(this);
//   logWin->show();
//
// The log window stays open while the main window is usable. Toggle via
// the Utilities menu or Ctrl+L.
//

class LogWindow : public QDialog {
    Q_OBJECT

public:
    // Log levels matching EmulatorController::logMessage
    enum LogLevel {
        Trace = 0,
        Debug = 1,
        Info = 2,
        Warning = 3,
        Error = 4,
    };

    explicit LogWindow(QWidget* parent = nullptr);
    ~LogWindow() override;

    // Public method for external use (e.g., from EmulatorController signal)
    void appendLog(const QString& message, int level);

    // Get the number of messages currently displayed
    int messageCount() const { return m_messageCount; }

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    void onClearLog();
    void onToggleAutoScroll(bool checked);
    void onFilterToggled();

    // Individual filter toggles
    void onToggleTrace(bool checked);
    void onToggleDebug(bool checked);
    void onToggleInfo(bool checked);
    void onToggleWarning(bool checked);
    void onToggleError(bool checked);

private:
    void setupUi();
    void setupConnections();

    // Format a log entry with color-coded HTML
    QString formatLogEntry(const QString& message, int level) const;

    // Remove oldest lines if buffer exceeds limit
    void trimBuffer();

    // Apply current filter to all text (rebuilds visible content)
    void applyFilter();

    // Update the message count label in the status area
    void updateMessageCount();

    // Returns true if a message with the given level should be visible
    bool isLevelVisible(int level) const;

    // UI components
    QToolBar* m_toolbar = nullptr;
    QPlainTextEdit* m_logView = nullptr;
    QCheckBox* m_autoScrollCheck = nullptr;
    QLabel* m_messageCountLabel = nullptr;

    // Filter actions
    QAction* m_actTrace = nullptr;
    QAction* m_actDebug = nullptr;
    QAction* m_actInfo = nullptr;
    QAction* m_actWarning = nullptr;
    QAction* m_actError = nullptr;
    QAction* m_actClear = nullptr;

    // Filter state
    bool m_filterTrace = false;
    bool m_filterDebug = false;
    bool m_filterInfo = true;
    bool m_filterWarning = true;
    bool m_filterError = true;

    // Buffer of all log entries (message, level) - for filtering
    struct LogEntry {
        QString formatted;
        int level;
    };
    QList<LogEntry> m_logBuffer;

    int m_messageCount = 0;
    static constexpr int MAX_BUFFER_LINES = 10000;
};
