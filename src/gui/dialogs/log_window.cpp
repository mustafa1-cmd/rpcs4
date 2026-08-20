// SPDX-FileCopyrightText: 2024 RPCS4 Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "gui/dialogs/log_window.hpp"
#include "core/Emulator.hpp"

#include <QCloseEvent>
#include <QTextBlock>
#include <QFontDatabase>
#include <QApplication>
#include <QTime>

// ============================================================================
// Construction / Destruction
// ============================================================================

LogWindow::LogWindow(QWidget* parent)
    : QDialog(parent, Qt::Window)
{
    setWindowTitle(QStringLiteral("RPCS4 Log"));
    setMinimumSize(700, 400);
    resize(900, 550);

    // Allow the window to be reused after close (hide instead of destroy)
    setAttribute(Qt::WA_DeleteOnClose, false);

    setupUi();
    setupConnections();
}

LogWindow::~LogWindow() = default;

// ============================================================================
// UI Setup
// ============================================================================

void LogWindow::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(4, 4, 4, 4);
    mainLayout->setSpacing(4);

    // -- Toolbar with filter buttons and controls --
    m_toolbar = new QToolBar(QStringLiteral("Log Toolbar"), this);
    m_toolbar->setMovable(false);
    m_toolbar->setStyleSheet(QStringLiteral(
        "QToolBar { spacing: 4px; padding: 2px; }"
        "QToolButton { padding: 4px 10px; }"
    ));

    // Filter level actions (toggleable)
    m_actTrace = m_toolbar->addAction(QStringLiteral("Trace"));
    m_actTrace->setCheckable(true);
    m_actTrace->setChecked(m_filterTrace);
    m_actTrace->setToolTip(QStringLiteral("Show/hide Trace level messages"));

    m_actDebug = m_toolbar->addAction(QStringLiteral("Debug"));
    m_actDebug->setCheckable(true);
    m_actDebug->setChecked(m_filterDebug);
    m_actDebug->setToolTip(QStringLiteral("Show/hide Debug level messages"));

    m_actInfo = m_toolbar->addAction(QStringLiteral("Info"));
    m_actInfo->setCheckable(true);
    m_actInfo->setChecked(m_filterInfo);
    m_actInfo->setToolTip(QStringLiteral("Show/hide Info level messages"));

    m_actWarning = m_toolbar->addAction(QStringLiteral("Warn"));
    m_actWarning->setCheckable(true);
    m_actWarning->setChecked(m_filterWarning);
    m_actWarning->setToolTip(QStringLiteral("Show/hide Warning level messages"));

    m_actError = m_toolbar->addAction(QStringLiteral("Error"));
    m_actError->setCheckable(true);
    m_actError->setChecked(m_filterError);
    m_actError->setToolTip(QStringLiteral("Show/hide Error level messages"));

    m_toolbar->addSeparator();

    // Clear button
    m_actClear = m_toolbar->addAction(QStringLiteral("Clear"));
    m_actClear->setToolTip(QStringLiteral("Clear all log messages"));

    // Spacer to push auto-scroll to the right
    auto* spacer = new QWidget(this);
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_toolbar->addWidget(spacer);

    // Auto-scroll checkbox in toolbar
    m_autoScrollCheck = new QCheckBox(QStringLiteral("Auto-Scroll"), m_toolbar);
    m_autoScrollCheck->setChecked(true);
    m_autoScrollCheck->setToolTip(QStringLiteral("Automatically scroll to the bottom on new messages"));
    m_toolbar->addWidget(m_autoScrollCheck);

    mainLayout->addWidget(m_toolbar);

    // -- Log display area --
    m_logView = new QPlainTextEdit(this);
    m_logView->setReadOnly(true);
    m_logView->setUndoRedoEnabled(false);
    m_logView->setLineWrapMode(QPlainTextEdit::NoWrap);
    m_logView->setContextMenuPolicy(Qt::DefaultContextMenu);

    // Use a monospace font
    QFont monoFont = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    monoFont.setPointSize(9);
    m_logView->setFont(monoFont);

    // Dark background for log area
    m_logView->setStyleSheet(QStringLiteral(
        "QPlainTextEdit {"
        "    background-color: #1e1e1e;"
        "    color: #d4d4d4;"
        "    border: 1px solid #3c3c3c;"
        "    selection-background-color: #264f78;"
        "    selection-color: #ffffff;"
        "}"
    ));

    mainLayout->addWidget(m_logView, 1);

    // -- Status bar area (message count) --
    auto* statusLayout = new QHBoxLayout();
    statusLayout->setContentsMargins(6, 2, 6, 2);

    m_messageCountLabel = new QLabel(QStringLiteral("Messages: 0"), this);
    m_messageCountLabel->setStyleSheet(QStringLiteral(
        "QLabel { color: #888888; font-size: 11px; }"
    ));
    statusLayout->addWidget(m_messageCountLabel);
    statusLayout->addStretch();

    mainLayout->addLayout(statusLayout);

    // Apply initial filter button styling
    onFilterToggled();
}

void LogWindow::setupConnections() {
    // Filter toggles
    connect(m_actTrace, &QAction::toggled, this, &LogWindow::onToggleTrace);
    connect(m_actDebug, &QAction::toggled, this, &LogWindow::onToggleDebug);
    connect(m_actInfo, &QAction::toggled, this, &LogWindow::onToggleInfo);
    connect(m_actWarning, &QAction::toggled, this, &LogWindow::onToggleWarning);
    connect(m_actError, &QAction::toggled, this, &LogWindow::onToggleError);

    // Clear
    connect(m_actClear, &QAction::triggered, this, &LogWindow::onClearLog);

    // Auto-scroll
    connect(m_autoScrollCheck, &QCheckBox::toggled, this, &LogWindow::onToggleAutoScroll);

    // Connect to emulator log signal
    connect(&EmulatorController::instance(), &EmulatorController::logMessage,
            this, &LogWindow::appendLog);
}

// ============================================================================
// Event Overrides
// ============================================================================

void LogWindow::closeEvent(QCloseEvent* event) {
    // Just hide the window so it can be re-shown without losing log state
    event->accept();
    hide();
}

// ============================================================================
// Public API
// ============================================================================

void LogWindow::appendLog(const QString& message, int level) {
    QString formatted = formatLogEntry(message, level);

    m_logBuffer.append({formatted, level});
    m_messageCount++;

    trimBuffer();

    // Only add to visible text if the level passes the current filter
    if (isLevelVisible(level)) {
        // Block signals during append to prevent redundant scrollbar updates
        QSignalBlocker blocker(m_logView);
        m_logView->appendHtml(formatted);

        if (m_autoScrollCheck->isChecked()) {
            QScrollBar* sb = m_logView->verticalScrollBar();
            sb->setValue(sb->maximum());
        }
    }

    updateMessageCount();
}

// ============================================================================
// Slots
// ============================================================================

void LogWindow::onClearLog() {
    m_logBuffer.clear();
    m_messageCount = 0;
    m_logView->clear();
    updateMessageCount();
}

void LogWindow::onToggleAutoScroll(bool checked) {
    Q_UNUSED(checked)
    // Auto-scroll state is read from m_autoScrollCheck->isChecked() at append time
}

void LogWindow::onToggleTrace(bool checked) {
    m_filterTrace = checked;
    onFilterToggled();
    applyFilter();
}

void LogWindow::onToggleDebug(bool checked) {
    m_filterDebug = checked;
    onFilterToggled();
    applyFilter();
}

void LogWindow::onToggleInfo(bool checked) {
    m_filterInfo = checked;
    onFilterToggled();
    applyFilter();
}

void LogWindow::onToggleWarning(bool checked) {
    m_filterWarning = checked;
    onFilterToggled();
    applyFilter();
}

void LogWindow::onToggleError(bool checked) {
    m_filterError = checked;
    onFilterToggled();
    applyFilter();
}

void LogWindow::onFilterToggled() {
    // Color-code the filter buttons based on their state and log level
    auto styleButton = [](QAction* action, const QString& baseColor, bool checked) {
        QString bgColor = checked ? baseColor : QStringLiteral("#3c3c3c");
        QString textColor = checked ? QStringLiteral("#000000") : QStringLiteral("#888888");
        action->setToolTip(checked
            ? QStringLiteral("Click to hide")
            : QStringLiteral("Click to show"));
    };

    styleButton(m_actTrace, QStringLiteral("#808080"), m_filterTrace);
    styleButton(m_actDebug, QStringLiteral("#569cd6"), m_filterDebug);
    styleButton(m_actInfo, QStringLiteral("#d4d4d4"), m_filterInfo);
    styleButton(m_actWarning, QStringLiteral("#dcdcaa"), m_filterWarning);
    styleButton(m_actError, QStringLiteral("#f44747"), m_filterError);
}

// ============================================================================
// Private Helpers
// ============================================================================

QString LogWindow::formatLogEntry(const QString& message, int level) const {
    // Get current time as HH:MM:SS.mmm
    QString timestamp = QTime::currentTime().toString(QStringLiteral("HH:mm:ss.zzz"));

    // Determine level string and color
    QString levelStr;
    QString levelColor;

    switch (level) {
    case Trace:
        levelStr = QStringLiteral("TRACE");
        levelColor = QStringLiteral("#808080");
        break;
    case Debug:
        levelStr = QStringLiteral("DEBUG");
        levelColor = QStringLiteral("#569cd6");
        break;
    case Info:
        levelStr = QStringLiteral("INFO ");
        levelColor = QStringLiteral("#d4d4d4");
        break;
    case Warning:
        levelStr = QStringLiteral("WARN ");
        levelColor = QStringLiteral("#dcdcaa");
        break;
    case Error:
        levelStr = QStringLiteral("ERROR");
        levelColor = QStringLiteral("#f44747");
        break;
    default:
        levelStr = QStringLiteral("?????");
        levelColor = QStringLiteral("#d4d4d4");
        break;
    }

    // Escape HTML in the message portion
    QString escapedMsg = message;
    escapedMsg.replace(QStringLiteral("&"), QStringLiteral("&amp;"));
    escapedMsg.replace(QStringLiteral("<"), QStringLiteral("&lt;"));
    escapedMsg.replace(QStringLiteral(">"), QStringLiteral("&gt;"));

    // Format: [timestamp] LEVEL  message
    return QStringLiteral(
        "<span style=\"color:#808080\">[%1]</span> "
        "<span style=\"color:%2; font-weight:bold\">%3</span> "
        "<span style=\"color:#d4d4d4\">%4</span>"
    ).arg(timestamp, levelColor, levelStr, escapedMsg);
}

void LogWindow::trimBuffer() {
    while (m_logBuffer.size() > MAX_BUFFER_LINES) {
        m_logBuffer.removeFirst();
    }
}

void LogWindow::applyFilter() {
    // Rebuild the visible log content from the buffer, respecting filters
    QSignalBlocker blocker(m_logView);
    m_logView->clear();

    bool anyFilterActive = m_filterTrace || m_filterDebug || m_filterInfo ||
                            m_filterWarning || m_filterError;

    if (!anyFilterActive) {
        // All filters off - show nothing
        return;
    }

    for (const auto& entry : m_logBuffer) {
        if (isLevelVisible(entry.level)) {
            m_logView->appendHtml(entry.formatted);
        }
    }

    if (m_autoScrollCheck->isChecked()) {
        QScrollBar* sb = m_logView->verticalScrollBar();
        sb->setValue(sb->maximum());
    }
}

void LogWindow::updateMessageCount() {
    // Count visible messages
    int visible = 0;
    for (const auto& entry : m_logBuffer) {
        if (isLevelVisible(entry.level)) {
            visible++;
        }
    }
    m_messageCountLabel->setText(
        QStringLiteral("Messages: %1 / %2").arg(visible).arg(m_messageCount));
}

bool LogWindow::isLevelVisible(int level) const {
    switch (level) {
    case Trace:  return m_filterTrace;
    case Debug:  return m_filterDebug;
    case Info:   return m_filterInfo;
    case Warning: return m_filterWarning;
    case Error:  return m_filterError;
    default:     return true;
    }
}
