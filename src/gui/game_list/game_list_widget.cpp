// SPDX-FileCopyrightText: 2024 RPCS4 Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "gui/game_list/game_list_widget.hpp"

#include <QPainter>
#include <QHeaderView>
#include <QPainterPath>
#include <QApplication>
#include <QFontMetrics>
#include <QVBoxLayout>
#include <QItemSelection>
#include <algorithm>

// ============================================================================
// GameListModel Implementation
// ============================================================================

GameListModel::GameListModel(QObject* parent)
    : QAbstractTableModel(parent) {}

int GameListModel::rowCount(const QModelIndex& parent) const {
    if (parent.isValid())
        return 0;
    return m_games.size();
}

int GameListModel::columnCount(const QModelIndex& parent) const {
    if (parent.isValid())
        return 0;
    return ColCount;
}

QVariant GameListModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() >= m_games.size() || index.column() >= ColCount)
        return {};

    const auto& game = m_games[index.row()];

    switch (role) {
    case Qt::DisplayRole:
        switch (index.column()) {
        case ColIcon:
            return {}; // Handled by delegate
        case ColTitle:
            return game.title;
        case ColVersion:
            return game.version;
        case ColSerial:
            return game.title_id;
        case ColFirmware:
            return game.firmware_version;
        case ColStatus:
            return game.compatibility.isEmpty() ? QStringLiteral("Unknown") : game.compatibility;
        case ColPlayTime:
            return game.play_time;
        case ColLastPlayed:
            if (game.last_played > 0) {
                return QDateTime::fromSecsSinceEpoch(game.last_played).toString("yyyy-MM-dd HH:mm");
            }
            return QStringLiteral("Never");
        default:
            return {};
        }

    case Qt::DecorationRole:
        if (index.column() == ColIcon && !game.icon.isNull()) {
            return game.icon.scaled(64, 64, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        }
        return {};

    case Qt::ToolTipRole:
        return QStringLiteral("%1 [%2]\n%3").arg(game.title, game.title_id, game.install_path);

    case Qt::UserRole:
        // Return the title_id for identification
        return game.title_id;

    case Qt::FontRole:
        if (index.column() == ColTitle) {
            QFont boldFont;
            boldFont.setBold(true);
            return boldFont;
        }
        return {};

    case Qt::TextAlignmentRole:
        if (index.column() == ColIcon)
            return static_cast<int>(Qt::AlignCenter);
        if (index.column() == ColVersion || index.column() == ColStatus ||
            index.column() == ColPlayTime || index.column() == ColLastPlayed)
            return static_cast<int>(Qt::AlignCenter);
        return static_cast<int>(Qt::AlignLeft | Qt::AlignVCenter);

    default:
        return {};
    }
}

QVariant GameListModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (role != Qt::DisplayRole || orientation != Qt::Horizontal)
        return {};

    static const QStringList headers = {
        QStringLiteral(""),           // Icon (no text header)
        QStringLiteral("Title"),      // ColTitle
        QStringLiteral("Version"),    // ColVersion
        QStringLiteral("Serial"),     // ColSerial
        QStringLiteral("Firmware"),   // ColFirmware
        QStringLiteral("Status"),     // ColStatus
        QStringLiteral("Play Time"),  // ColPlayTime
        QStringLiteral("Last Played"), // ColLastPlayed
    };

    if (section >= 0 && section < headers.size())
        return headers[section];
    return {};
}

void GameListModel::sort(int column, Qt::SortOrder order) {
    beginResetModel();

    std::stable_sort(m_games.begin(), m_games.end(),
        [column, order](const GameInfo& a, const GameInfo& b) -> bool {
            int cmp = 0;

            switch (column) {
            case ColTitle:
                cmp = a.title.compare(b.title, Qt::CaseInsensitive);
                break;
            case ColVersion:
                cmp = a.version.compare(b.version);
                break;
            case ColSerial:
                cmp = a.title_id.compare(b.title_id);
                break;
            case ColFirmware:
                cmp = a.firmware_version.compare(b.firmware_version);
                break;
            case ColStatus:
                cmp = a.compatibility.compare(b.compatibility);
                break;
            case ColPlayTime:
                cmp = a.play_time.compare(b.play_time);
                break;
            case ColLastPlayed:
                if (a.last_played < b.last_played) cmp = -1;
                else if (a.last_played > b.last_played) cmp = 1;
                break;
            default:
                cmp = a.title.compare(b.title, Qt::CaseInsensitive);
                break;
            }

            return (order == Qt::AscendingOrder) ? (cmp < 0) : (cmp > 0);
        });

    endResetModel();
}

void GameListModel::setGames(const QList<GameInfo>& games) {
    beginResetModel();
    m_games = games;
    endResetModel();
}

GameInfo GameListModel::gameAt(int row) const {
    if (row >= 0 && row < m_games.size())
        return m_games[row];
    return {};
}

GameInfo GameListModel::gameAt(const QModelIndex& index) const {
    if (!index.isValid())
        return {};
    return gameAt(index.row());
}

int GameListModel::rowForTitleId(const QString& titleId) const {
    for (int i = 0; i < m_games.size(); ++i) {
        if (m_games[i].title_id == titleId)
            return i;
    }
    return -1;
}

void GameListModel::clear() {
    beginResetModel();
    m_games.clear();
    endResetModel();
}

// ============================================================================
// GameIconDelegate Implementation
// ============================================================================

GameIconDelegate::GameIconDelegate(QObject* parent)
    : QStyledItemDelegate(parent) {}

void GameIconDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option,
                             const QModelIndex& index) const {
    QStyledItemDelegate::paint(painter, option, index);

    QVariant iconData = index.data(Qt::DecorationRole);
    if (!iconData.isValid())
        return;

    QPixmap pixmap = iconData.value<QPixmap>();
    if (pixmap.isNull())
        return;

    painter->save();
    painter->setRenderHint(QPainter::SmoothPixmapTransform, true);

    // Draw centered in the cell with padding
    QRect cellRect = option.rect;
    int size = qMin(cellRect.width() - 8, cellRect.height() - 8);
    size = qMin(size, 64);
    QRect iconRect(cellRect.x() + (cellRect.width() - size) / 2,
                   cellRect.y() + (cellRect.height() - size) / 2,
                   size, size);

    // Clip to rounded rect for a nice look
    QPainterPath path;
    path.addRoundedRect(iconRect, 4, 4);
    painter->setClipPath(path);

    // Scale to fit
    QPixmap scaled = pixmap.scaled(size, size, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    int xOff = (size - scaled.width()) / 2;
    int yOff = (size - scaled.height()) / 2;
    painter->drawPixmap(iconRect.x() + xOff, iconRect.y() + yOff, scaled);

    painter->restore();
}

QSize GameIconDelegate::sizeHint(const QStyleOptionViewItem& option,
                                 const QModelIndex& index) const {
    Q_UNUSED(option)
    Q_UNUSED(index)
    return {80, 68};
}

// ============================================================================
// GameStatusDelegate Implementation
// ============================================================================

GameStatusDelegate::GameStatusDelegate(QObject* parent)
    : QStyledItemDelegate(parent) {}

void GameStatusDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option,
                               const QModelIndex& index) const {
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    QString status = index.data(Qt::DisplayRole).toString();
    QRect rect = option.rect;

    // Define colors for each compatibility status
    QColor bgColor;
    QColor textColor = QColor(255, 255, 255);

    if (status == QStringLiteral("Playable")) {
        bgColor = QColor(0x4C, 0xAF, 0x50);   // Green
    } else if (status == QStringLiteral("Ingame")) {
        bgColor = QColor(0xFF, 0xC1, 0x07);   // Yellow
        textColor = QColor(0x1a, 0x1a, 0x2e); // Dark text on yellow
    } else if (status == QStringLiteral("Intro")) {
        bgColor = QColor(0xFF, 0x98, 0x00);   // Orange
        textColor = QColor(0x1a, 0x1a, 0x2e); // Dark text on orange
    } else if (status == QStringLiteral("Boots")) {
        bgColor = QColor(0xFF, 0x98, 0x00);   // Orange
        textColor = QColor(0x1a, 0x1a, 0x2e);
    } else if (status == QStringLiteral("Broken")) {
        bgColor = QColor(0xF4, 0x43, 0x36);   // Red
    } else if (status == QStringLiteral("Nothing")) {
        bgColor = QColor(0xF4, 0x43, 0x36);   // Red
    } else if (status == QStringLiteral("Loadable")) {
        bgColor = QColor(0xFF, 0x98, 0x00);   // Orange
        textColor = QColor(0x1a, 0x1a, 0x2e);
    } else {
        bgColor = QColor(0x9E, 0x9E, 0x9E);   // Gray
    }

    // Draw selection background if selected
    if (option.state & QStyle::State_Selected) {
        painter->fillRect(rect, QColor(0x53, 0x34, 0x83));
    }

    // Calculate badge size
    QFont font = option.font;
    font.setPointSize(10);
    font.setBold(true);
    painter->setFont(font);
    QFontMetrics fm(font);
    int textWidth = fm.horizontalAdvance(status);
    int badgePaddingH = 12;
    int badgePaddingV = 4;
    int badgeWidth = textWidth + badgePaddingH * 2;
    int badgeHeight = fm.height() + badgePaddingV * 2;

    // Center the badge in the cell
    QRect badgeRect(
        rect.x() + (rect.width() - badgeWidth) / 2,
        rect.y() + (rect.height() - badgeHeight) / 2,
        badgeWidth,
        badgeHeight
    );

    // Draw rounded badge background
    QPainterPath path;
    path.addRoundedRect(badgeRect, 10, 10);
    painter->fillPath(path, bgColor);

    // Draw text
    painter->setPen(textColor);
    painter->drawText(badgeRect, Qt::AlignCenter, status);

    painter->restore();
}

QSize GameStatusDelegate::sizeHint(const QStyleOptionViewItem& option,
                                   const QModelIndex& index) const {
    Q_UNUSED(option)
    Q_UNUSED(index)
    return {90, 36};
}

// ============================================================================
// GameListWidget Implementation
// ============================================================================

GameListWidget::GameListWidget(QWidget* parent)
    : QWidget(parent) {
    setupUi();
    setupConnections();
}

void GameListWidget::setupUi() {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    // Create model
    m_model = new GameListModel(this);

    // Create proxy model for filtering and sorting
    m_proxyModel = new QSortFilterProxyModel(this);
    m_proxyModel->setSourceModel(m_model);
    m_proxyModel->setSortCaseSensitivity(Qt::CaseInsensitive);
    m_proxyModel->setFilterCaseSensitivity(Qt::CaseInsensitive);
    m_proxyModel->setFilterKeyColumn(-1); // Filter across all columns

    // Create table view
    m_tableView = new QTableView(this);
    m_tableView->setModel(m_proxyModel);
    m_tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableView->setAlternatingRowColors(true);
    m_tableView->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_tableView->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_tableView->setShowGrid(false);
    m_tableView->setSortingEnabled(true);
    m_tableView->verticalHeader()->setDefaultSectionSize(72);
    m_tableView->verticalHeader()->hide();
    m_tableView->setContextMenuPolicy(Qt::CustomContextMenu);
    m_tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_tableView->setWordWrap(false);
    m_tableView->setMouseTracking(true);

    // Set delegates
    m_iconDelegate = new GameIconDelegate(this);
    m_statusDelegate = new GameStatusDelegate(this);
    m_tableView->setItemDelegateForColumn(GameListModel::ColIcon, m_iconDelegate);
    m_tableView->setItemDelegateForColumn(GameListModel::ColStatus, m_statusDelegate);

    // Configure column sizes
    m_tableView->setColumnWidth(GameListModel::ColIcon, 80);
    m_tableView->horizontalHeader()->setSectionResizeMode(GameListModel::ColIcon, QHeaderView::Fixed);

    m_tableView->setColumnWidth(GameListModel::ColVersion, 80);
    m_tableView->horizontalHeader()->setSectionResizeMode(GameListModel::ColVersion, QHeaderView::Fixed);

    m_tableView->setColumnWidth(GameListModel::ColSerial, 120);
    m_tableView->horizontalHeader()->setSectionResizeMode(GameListModel::ColSerial, QHeaderView::Fixed);

    m_tableView->setColumnWidth(GameListModel::ColFirmware, 80);
    m_tableView->horizontalHeader()->setSectionResizeMode(GameListModel::ColFirmware, QHeaderView::Fixed);

    m_tableView->setColumnWidth(GameListModel::ColStatus, 100);
    m_tableView->horizontalHeader()->setSectionResizeMode(GameListModel::ColStatus, QHeaderView::Fixed);

    m_tableView->setColumnWidth(GameListModel::ColPlayTime, 80);
    m_tableView->horizontalHeader()->setSectionResizeMode(GameListModel::ColPlayTime, QHeaderView::Fixed);

    m_tableView->setColumnWidth(GameListModel::ColLastPlayed, 130);
    m_tableView->horizontalHeader()->setSectionResizeMode(GameListModel::ColLastPlayed, QHeaderView::Fixed);

    // Title column stretches
    m_tableView->horizontalHeader()->setSectionResizeMode(GameListModel::ColTitle, QHeaderView::Stretch);

    // Default sort
    m_tableView->sortByColumn(GameListModel::ColTitle, Qt::AscendingOrder);

    layout->addWidget(m_tableView);
}

void GameListWidget::setupConnections() {
    connect(m_tableView, &QTableView::doubleClicked,
            this, &GameListWidget::onDoubleClicked);

    connect(m_tableView->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &GameListWidget::onSelectionChanged);

    connect(m_tableView, &QTableView::customContextMenuRequested,
            this, &GameListWidget::onContextMenu);
}

void GameListWidget::setGames(const QList<GameInfo>& games) {
    m_model->setGames(games);
}

const GameInfo* GameListWidget::selectedGame() const {
    auto indexes = m_tableView->selectionModel()->selectedRows();
    if (indexes.isEmpty())
        return nullptr;
    int sourceRow = m_proxyModel->mapToSource(indexes.first()).row();
    // We need to be careful here: we return a pointer into the model's internal list.
    // This is valid as long as the model isn't modified.
    return nullptr; // We use selectedGameCopy() instead for safety.
}

GameInfo GameListWidget::selectedGameCopy() const {
    auto indexes = m_tableView->selectionModel()->selectedRows();
    if (indexes.isEmpty())
        return {};
    QModelIndex sourceIndex = m_proxyModel->mapToSource(indexes.first());
    return m_model->gameAt(sourceIndex.row());
}

bool GameListWidget::hasSelection() const {
    return m_tableView->selectionModel()->hasSelection();
}

void GameListWidget::setFilterText(const QString& text) {
    m_proxyModel->setFilterFixedString(text);
}

void GameListWidget::setShowHidden(bool show) {
    m_showHidden = show;
    // Re-apply filter: if not showing hidden, we need a custom filter
    // For now we rely on the model containing only visible games.
    // The MainWindow controls which games are passed to setGames().
}

void GameListWidget::clearSelection() {
    m_tableView->selectionModel()->clearSelection();
}

void GameListWidget::setEnabled(bool enabled) {
    m_tableView->setEnabled(enabled);
    QWidget::setEnabled(enabled);
}

void GameListWidget::setColumnHidden(int column, bool hidden) {
    m_tableView->setColumnHidden(column, hidden);
}

void GameListWidget::sortByColumn(int column, Qt::SortOrder order) {
    m_tableView->sortByColumn(column, order);
}

void GameListWidget::onDoubleClicked(const QModelIndex& index) {
    QModelIndex sourceIndex = m_proxyModel->mapToSource(index);
    GameInfo game = m_model->gameAt(sourceIndex);
    if (!game.title_id.isEmpty()) {
        emit gameDoubleClicked(game);
    }
}

void GameListWidget::onSelectionChanged(const QItemSelection& selected,
                                        const QItemSelection& deselected) {
    Q_UNUSED(deselected)
    if (selected.indexes().isEmpty()) {
        emit gameSelected(nullptr);
        return;
    }
    // Use the first column's index from selection
    QModelIndex sourceIndex = m_proxyModel->mapToSource(selected.indexes().first());
    const GameInfo* gamePtr = nullptr;
    const auto& games = m_model->games();
    int row = sourceIndex.row();
    if (row >= 0 && row < games.size()) {
        gamePtr = &games[row];
    }
    emit gameSelected(gamePtr);
}

void GameListWidget::onContextMenu(const QPoint& pos) {
    QModelIndex index = m_tableView->indexAt(pos);
    if (!index.isValid())
        return;

    QModelIndex sourceIndex = m_proxyModel->mapToSource(index);
    GameInfo game = m_model->gameAt(sourceIndex);
    if (game.title_id.isEmpty())
        return;

    QPoint globalPos = m_tableView->viewport()->mapToGlobal(pos);
    emit contextMenuRequested(globalPos, game);
}

void GameListWidget::selectGame(const QString& titleId) {
    int sourceRow = m_model->rowForTitleId(titleId);
    if (sourceRow < 0)
        return;

    QModelIndex proxyIndex = m_proxyModel->mapFromSource(m_model->index(sourceRow, 0));
    if (proxyIndex.isValid()) {
        m_tableView->selectRow(proxyIndex.row());
        m_tableView->scrollTo(proxyIndex, QAbstractItemView::EnsureVisible);
    }
}
