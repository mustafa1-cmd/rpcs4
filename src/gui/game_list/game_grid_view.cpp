// SPDX-FileCopyrightText: 2024 RPCS4 Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "gui/game_list/game_grid_view.hpp"

#include <QPainter>
#include <QPainterPath>
#include <QApplication>
#include <QFontMetrics>
#include <QVBoxLayout>
#include <QItemSelection>
#include <QSortFilterProxyModel>
#include <QLinearGradient>

// ============================================================================
// GameGridModel Implementation
// ============================================================================

GameGridModel::GameGridModel(QObject* parent)
    : QAbstractListModel(parent) {}

int GameGridModel::rowCount(const QModelIndex& parent) const {
    if (parent.isValid())
        return 0;
    return m_games.size();
}

QVariant GameGridModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() >= m_games.size())
        return {};

    const auto& game = m_games[index.row()];

    switch (role) {
    case Qt::DisplayRole:
        return game.title;
    case Qt::DecorationRole:
        return game.cover_art.isNull() ? game.icon : game.cover_art;
    case GameTitleRole:
        return game.title;
    case GameSerialRole:
        return game.title_id;
    case GameIconRole:
        return game.icon;
    case GameCoverRole:
        return game.cover_art;
    case GameVersionRole:
        return game.version;
    case GameCompatibilityRole:
        return game.compatibility;
    case GameTitleIdRole:
        return game.title_id;
    case Qt::ToolTipRole:
        return QStringLiteral("%1 [%2]\n%3\nVersion: %4").arg(
            game.title, game.title_id, game.install_path, game.version);
    default:
        return {};
    }
}

void GameGridModel::setGames(const QList<GameInfo>& games) {
    beginResetModel();
    m_games = games;
    endResetModel();
}

GameInfo GameGridModel::gameAt(int row) const {
    if (row >= 0 && row < m_games.size())
        return m_games[row];
    return {};
}

int GameGridModel::rowForTitleId(const QString& titleId) const {
    for (int i = 0; i < m_games.size(); ++i) {
        if (m_games[i].title_id == titleId)
            return i;
    }
    return -1;
}

void GameGridModel::clear() {
    beginResetModel();
    m_games.clear();
    endResetModel();
}

// ============================================================================
// GameCardDelegate Implementation
// ============================================================================

GameCardDelegate::GameCardDelegate(QObject* parent)
    : QStyledItemDelegate(parent) {}

void GameCardDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option,
                             const QModelIndex& index) const {
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setRenderHint(QPainter::SmoothPixmapTransform, true);

    const QRect cardRect = option.rect.adjusted(2, 2, -2, -2);
    bool isSelected = option.state & QStyle::State_Selected;
    bool isHovered = option.state & QStyle::State_MouseOver;

    // Card background
    QColor bgColor = QColor(0x16, 0x21, 0x3e);
    QColor borderColor = QColor(0x2a, 0x2a, 0x4a);

    if (isSelected) {
        bgColor = QColor(0x53, 0x34, 0x83);
        borderColor = QColor(0x7a, 0x5a, 0xaa);
    } else if (isHovered) {
        bgColor = QColor(0x22, 0x22, 0x4a);
        borderColor = QColor(0x3a, 0x3a, 0x5a);
    }

    drawRoundedRect(painter, cardRect, CARD_RADIUS, bgColor, borderColor);

    // Cover art area
    int coverPadding = 8;
    QRect coverRect(
        cardRect.x() + coverPadding,
        cardRect.y() + coverPadding,
        cardRect.width() - coverPadding * 2,
        cardRect.height() - 58  // Leave room for text at bottom
    );

    // Clip the cover art to the rounded area
    QPainterPath clipPath;
    clipPath.addRoundedRect(coverRect, 4, 4);
    painter->setClipPath(clipPath);

    // Try to get cover art, fall back to icon
    QVariant coverData = index.data(GameCoverRole);
    QPixmap coverPixmap;
    if (coverData.isValid()) {
        coverPixmap = coverData.value<QPixmap>();
    }
    if (coverPixmap.isNull()) {
        QVariant iconData = index.data(GameIconRole);
        if (iconData.isValid()) {
            coverPixmap = iconData.value<QPixmap>();
        }
    }

    if (!coverPixmap.isNull()) {
        // Scale the image to fill the cover area, maintaining aspect ratio
        QPixmap scaled = coverPixmap.scaled(
            coverRect.size(), Qt::KeepAspectRatio, Qt::SmoothTransformation);

        // Center the scaled image in the cover area
        int xOff = (coverRect.width() - scaled.width()) / 2;
        int yOff = (coverRect.height() - scaled.height()) / 2;
        painter->drawPixmap(coverRect.x() + xOff, coverRect.y() + yOff, scaled);
    } else {
        // No image available - draw a default placeholder
        drawDefaultIcon(painter, coverRect);
    }

    // Reset clip for text drawing
    painter->setClipping(false);

    // Draw text area at the bottom of the card
    int textAreaY = coverRect.bottom() + 6;
    QRect textArea(
        cardRect.x() + coverPadding,
        textAreaY,
        cardRect.width() - coverPadding * 2,
        cardRect.bottom() - textAreaY + coverPadding
    );

    // Game title
    QString title = index.data(GameTitleRole).toString();
    QFont titleFont = option.font;
    titleFont.setPointSize(11);
    titleFont.setBold(true);
    painter->setFont(titleFont);

    QFontMetrics titleFm(titleFont);
    QString elidedTitle = titleFm.elidedText(title, Qt::ElideRight, textArea.width());
    painter->setPen(QColor(0xe0, 0xe0, 0xe0));
    painter->drawText(textArea.x(), textArea.y() + titleFm.ascent(), elidedTitle);

    // Serial
    QString serial = index.data(GameSerialRole).toString();
    QFont serialFont = option.font;
    serialFont.setPointSize(9);
    painter->setFont(serialFont);
    QFontMetrics serialFm(serialFont);
    QString elidedSerial = serialFm.elidedText(serial, Qt::ElideRight, textArea.width());
    painter->setPen(QColor(0x88, 0x88, 0xaa));
    painter->drawText(textArea.x(), textArea.y() + titleFm.height() + 2 + serialFm.ascent(),
                      elidedSerial);

    // Draw a subtle PlayStation-style badge in the top-right corner
    drawPlayStationBadge(painter, cardRect);

    painter->restore();
}

QSize GameCardDelegate::sizeHint(const QStyleOptionViewItem& option,
                                 const QModelIndex& index) const {
    Q_UNUSED(option)
    Q_UNUSED(index)
    return {CARD_WIDTH + CARD_SPACING, CARD_HEIGHT + CARD_SPACING};
}

void GameCardDelegate::drawRoundedRect(QPainter* painter, const QRect& rect, int radius,
                                        const QColor& fillColor,
                                        const QColor& borderColor) const {
    QPainterPath path;
    path.addRoundedRect(rect, radius, radius);

    // Shadow effect
    painter->setPen(Qt::NoPen);
    painter->setBrush(QColor(0, 0, 0, 40));
    painter->drawPath(path.translated(2, 2));

    // Card fill
    painter->setBrush(fillColor);
    painter->setPen(QPen(borderColor, 1));
    painter->drawPath(path);
}

void GameCardDelegate::drawDefaultIcon(QPainter* painter, const QRect& rect) const {
    // Draw a gradient background as placeholder
    QLinearGradient gradient(rect.topLeft(), rect.bottomRight());
    gradient.setColorAt(0, QColor(0x1a, 0x1a, 0x3e));
    gradient.setColorAt(1, QColor(0x0f, 0x34, 0x60));
    painter->fillRect(rect, gradient);

    // Draw a simple PS4 controller silhouette / disc icon
    painter->setPen(QColor(0x3a, 0x3a, 0x6a));
    painter->setBrush(Qt::NoBrush);

    int cx = rect.center().x();
    int cy = rect.center().y();
    int r = qMin(rect.width(), rect.height()) / 4;

    // Circle
    painter->drawEllipse(QPoint(cx, cy), r, r);

    // Cross/plus in the center
    int lineLen = r / 2;
    painter->setPen(QPen(QColor(0x3a, 0x3a, 0x6a), 2));
    painter->drawLine(cx - lineLen, cy, cx + lineLen, cy);
    painter->drawLine(cx, cy - lineLen, cx, cy + lineLen);
}

void GameCardDelegate::drawPlayStationBadge(QPainter* painter, const QRect& cardRect) const {
    // Small "PS4" badge in top-right corner
    QRect badgeRect(cardRect.right() - 36, cardRect.top() + 4, 32, 16);

    QPainterPath path;
    path.addRoundedRect(badgeRect, 3, 3);
    painter->fillPath(path, QColor(0, 0, 0, 120));

    QFont font;
    font.setPointSize(7);
    font.setBold(true);
    painter->setFont(font);
    painter->setPen(QColor(0xe9, 0x45, 0x60));
    painter->drawText(badgeRect, Qt::AlignCenter, QStringLiteral("PS4"));
}

// ============================================================================
// GameGridView Implementation
// ============================================================================

GameGridView::GameGridView(QWidget* parent)
    : QWidget(parent) {
    setupUi();
    setupConnections();
}

void GameGridView::setupUi() {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    // Create model
    m_model = new GameGridModel(this);

    // Create proxy model for filtering
    auto* proxyModel = new QSortFilterProxyModel(this);
    proxyModel->setSourceModel(m_model);
    proxyModel->setFilterCaseSensitivity(Qt::CaseInsensitive);
    proxyModel->setFilterRole(GameGridModel::GameTitleRole);

    // Create list view in icon mode
    m_listView = new QListView(this);
    m_listView->setModel(proxyModel);
    m_listView->setViewMode(QListView::IconMode);
    m_listView->setResizeMode(QListView::Adjust);
    m_listView->setFlow(QListView::LeftToRight);
    m_listView->setWrapping(true);
    m_listView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_listView->setSelectionBehavior(QAbstractItemView::SelectItems);
    m_listView->setGridSize(QSize(GameCardDelegate::CARD_WIDTH + GameCardDelegate::CARD_SPACING,
                                  GameCardDelegate::CARD_HEIGHT + GameCardDelegate::CARD_SPACING));
    m_listView->setSpacing(0);
    m_listView->setContentsMargins(10, 10, 10, 10);
    m_listView->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_listView->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_listView->setContextMenuPolicy(Qt::CustomContextMenu);
    m_listView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_listView->setMouseTracking(true);
    m_listView->setAttribute(Qt::WA_Hover, true);

    // Set custom delegate
    m_delegate = new GameCardDelegate(this);
    m_listView->setItemDelegate(m_delegate);

    layout->addWidget(m_listView);
}

void GameGridView::setupConnections() {
    connect(m_listView, &QListView::doubleClicked,
            this, &GameGridView::onDoubleClicked);

    connect(m_listView->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &GameGridView::onSelectionChanged);

    connect(m_listView, &QListView::customContextMenuRequested,
            this, &GameGridView::onContextMenu);
}

void GameGridView::setGames(const QList<GameInfo>& games) {
    m_model->setGames(games);
}

GameInfo GameGridView::selectedGameCopy() const {
    auto indexes = m_listView->selectionModel()->selectedIndexes();
    if (indexes.isEmpty())
        return {};

    // Get the proxy model
    auto* proxy = qobject_cast<QSortFilterProxyModel*>(m_listView->model());
    if (!proxy)
        return {};

    QModelIndex sourceIndex = proxy->mapToSource(indexes.first());
    return m_model->gameAt(sourceIndex.row());
}

bool GameGridView::hasSelection() const {
    return m_listView->selectionModel()->hasSelection();
}

void GameGridView::setFilterText(const QString& text) {
    auto* proxy = qobject_cast<QSortFilterProxyModel*>(m_listView->model());
    if (proxy) {
        proxy->setFilterFixedString(text);
    }
}

void GameGridView::clearSelection() {
    m_listView->selectionModel()->clearSelection();
}

void GameGridView::setEnabled(bool enabled) {
    m_listView->setEnabled(enabled);
    QWidget::setEnabled(enabled);
}

void GameGridView::selectGame(const QString& titleId) {
    int sourceRow = m_model->rowForTitleId(titleId);
    if (sourceRow < 0)
        return;

    auto* proxy = qobject_cast<QSortFilterProxyModel*>(m_listView->model());
    if (!proxy)
        return;

    QModelIndex proxyIndex = proxy->mapFromSource(m_model->index(sourceRow, 0));
    if (proxyIndex.isValid()) {
        m_listView->selectionModel()->select(proxyIndex, QItemSelectionModel::Select | QItemSelectionModel::Clear);
        m_listView->scrollTo(proxyIndex, QAbstractItemView::EnsureVisible);
    }
}

void GameGridView::onDoubleClicked(const QModelIndex& index) {
    auto* proxy = qobject_cast<QSortFilterProxyModel*>(m_listView->model());
    if (!proxy)
        return;

    QModelIndex sourceIndex = proxy->mapToSource(index);
    GameInfo game = m_model->gameAt(sourceIndex.row());
    if (!game.title_id.isEmpty()) {
        emit gameDoubleClicked(game);
    }
}

void GameGridView::onSelectionChanged(const QItemSelection& selected,
                                       const QItemSelection& deselected) {
    Q_UNUSED(deselected)
    if (selected.indexes().isEmpty()) {
        emit gameSelected(nullptr);
        return;
    }

    auto* proxy = qobject_cast<QSortFilterProxyModel*>(m_listView->model());
    if (!proxy)
        return;

    QModelIndex sourceIndex = proxy->mapToSource(selected.indexes().first());
    const GameInfo* gamePtr = nullptr;
    const auto& games = m_model->games();
    int row = sourceIndex.row();
    if (row >= 0 && row < games.size()) {
        gamePtr = &games[row];
    }
    emit gameSelected(gamePtr);
}

void GameGridView::onContextMenu(const QPoint& pos) {
    QModelIndex index = m_listView->indexAt(pos);
    if (!index.isValid())
        return;

    auto* proxy = qobject_cast<QSortFilterProxyModel*>(m_listView->model());
    if (!proxy)
        return;

    QModelIndex sourceIndex = proxy->mapToSource(index);
    GameInfo game = m_model->gameAt(sourceIndex.row());
    if (game.title_id.isEmpty())
        return;

    QPoint globalPos = m_listView->viewport()->mapToGlobal(pos);
    emit contextMenuRequested(globalPos, game);
}
