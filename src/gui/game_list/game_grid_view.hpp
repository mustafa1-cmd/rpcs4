// SPDX-FileCopyrightText: 2024 RPCS4 Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QWidget>
#include <QListView>
#include <QAbstractListModel>
#include <QStyledItemDelegate>
#include <QList>
#include <QItemSelection>

#include "util/game_info.hpp"

// ============================================================================
// GameGridModel - QAbstractListModel for grid display
// ============================================================================

class GameGridModel : public QAbstractListModel {
    Q_OBJECT

public:
    enum Roles {
        GameTitleRole = Qt::UserRole + 1,
        GameSerialRole,
        GameIconRole,
        GameCoverRole,
        GameVersionRole,
        GameCompatibilityRole,
        GameTitleIdRole,
    };

    explicit GameGridModel(QObject* parent = nullptr);
    ~GameGridModel() override = default;

    // QAbstractListModel interface
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;

    // Data management
    void setGames(const QList<GameInfo>& games);
    const QList<GameInfo>& games() const { return m_games; }
    GameInfo gameAt(int row) const;
    int rowForTitleId(const QString& titleId) const;
    void clear();

private:
    QList<GameInfo> m_games;
};

// ============================================================================
// GameCardDelegate - Custom delegate for rendering game cards in the grid
// ============================================================================

class GameCardDelegate : public QStyledItemDelegate {
    Q_OBJECT

public:
    static constexpr int CARD_WIDTH = 160;
    static constexpr int CARD_HEIGHT = 220;
    static constexpr int CARD_RADIUS = 8;
    static constexpr int CARD_SPACING = 10;

    explicit GameCardDelegate(QObject* parent = nullptr);
    ~GameCardDelegate() override = default;

    void paint(QPainter* painter, const QStyleOptionViewItem& option,
               const QModelIndex& index) const override;
    QSize sizeHint(const QStyleOptionViewItem& option,
                   const QModelIndex& index) const override;

private:
    void drawRoundedRect(QPainter* painter, const QRect& rect, int radius,
                         const QColor& fillColor, const QColor& borderColor) const;
    void drawDefaultIcon(QPainter* painter, const QRect& rect) const;
    void drawPlayStationBadge(QPainter* painter, const QRect& rect) const;
};

// ============================================================================
// GameGridView - Grid view widget for games
// ============================================================================

class GameGridView : public QWidget {
    Q_OBJECT

public:
    explicit GameGridView(QWidget* parent = nullptr);
    ~GameGridView() override = default;

    // Set the game data
    void setGames(const QList<GameInfo>& games);

    // Get the currently selected game
    GameInfo selectedGameCopy() const;
    bool hasSelection() const;

    // Get underlying views
    GameGridModel* model() const { return m_model; }
    QListView* listView() const { return m_listView; }

    // Filtering
    void setFilterText(const QString& text);

    // Selection control
    void clearSelection();
    void setEnabled(bool enabled);

    // Select a specific game
    void selectGame(const QString& titleId);

signals:
    void gameDoubleClicked(const GameInfo& game);
    void gameSelected(const GameInfo* game);
    void contextMenuRequested(const QPoint& globalPos, const GameInfo& game);

private slots:
    void onDoubleClicked(const QModelIndex& index);
    void onSelectionChanged(const QItemSelection& selected, const QItemSelection& deselected);
    void onContextMenu(const QPoint& pos);

private:
    void setupUi();
    void setupConnections();

    GameGridModel* m_model = nullptr;
    QListView* m_listView = nullptr;
    GameCardDelegate* m_delegate = nullptr;
};
