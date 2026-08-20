// SPDX-FileCopyrightText: 2024 RPCS4 Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QWidget>
#include <QTableView>
#include <QAbstractTableModel>
#include <QSortFilterProxyModel>
#include <QStyledItemDelegate>
#include <QList>
#include <QItemSelection>
#include <functional>

#include "util/game_info.hpp"

// ============================================================================
// GameListModel - QAbstractTableModel for the game list
// ============================================================================

class GameListModel : public QAbstractTableModel {
    Q_OBJECT

public:
    enum Columns {
        ColIcon = 0,
        ColTitle,
        ColVersion,
        ColSerial,
        ColFirmware,
        ColStatus,
        ColPlayTime,
        ColLastPlayed,
        ColCount
    };

    explicit GameListModel(QObject* parent = nullptr);
    ~GameListModel() override = default;

    // QAbstractTableModel interface
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;
    void sort(int column, Qt::SortOrder order = Qt::AscendingOrder) override;

    // Data management
    void setGames(const QList<GameInfo>& games);
    const QList<GameInfo>& games() const { return m_games; }
    GameInfo gameAt(int row) const;
    GameInfo gameAt(const QModelIndex& index) const;
    int rowForTitleId(const QString& titleId) const;
    void clear();

private:
    QList<GameInfo> m_games;
};

// ============================================================================
// GameIconDelegate - Renders game icons in the Icon column
// ============================================================================

class GameIconDelegate : public QStyledItemDelegate {
    Q_OBJECT

public:
    explicit GameIconDelegate(QObject* parent = nullptr);
    ~GameIconDelegate() override = default;

    void paint(QPainter* painter, const QStyleOptionViewItem& option,
               const QModelIndex& index) const override;
    QSize sizeHint(const QStyleOptionViewItem& option,
                   const QModelIndex& index) const override;
};

// ============================================================================
// GameStatusDelegate - Renders colored compatibility badges
// ============================================================================

class GameStatusDelegate : public QStyledItemDelegate {
    Q_OBJECT

public:
    explicit GameStatusDelegate(QObject* parent = nullptr);
    ~GameStatusDelegate() override = default;

    void paint(QPainter* painter, const QStyleOptionViewItem& option,
               const QModelIndex& index) const override;
    QSize sizeHint(const QStyleOptionViewItem& option,
                   const QModelIndex& index) const override;
};

// ============================================================================
// GameListWidget - The main game list view (table mode)
// ============================================================================

class GameListWidget : public QWidget {
    Q_OBJECT

public:
    explicit GameListWidget(QWidget* parent = nullptr);
    ~GameListWidget() override = default;

    // Set the game data
    void setGames(const QList<GameInfo>& games);

    // Get the currently selected game (or null if none)
    const GameInfo* selectedGame() const;
    GameInfo selectedGameCopy() const;
    bool hasSelection() const;

    // Get the underlying model and views
    GameListModel* model() const { return m_model; }
    QTableView* tableView() const { return m_tableView; }
    QSortFilterProxyModel* proxyModel() const { return m_proxyModel; }

    // Filtering
    void setFilterText(const QString& text);
    void setShowHidden(bool show);

    // Selection control
    void clearSelection();
    void setEnabled(bool enabled);

    // Column visibility
    void setColumnHidden(int column, bool hidden);

    // Sort control
    void sortByColumn(int column, Qt::SortOrder order);

signals:
    void gameDoubleClicked(const GameInfo& game);
    void gameSelected(const GameInfo* game);
    void contextMenuRequested(const QPoint& globalPos, const GameInfo& game);

public slots:
    void selectGame(const QString& titleId);

private slots:
    void onDoubleClicked(const QModelIndex& index);
    void onSelectionChanged(const QItemSelection& selected, const QItemSelection& deselected);
    void onContextMenu(const QPoint& pos);

private:
    void setupUi();
    void setupConnections();

    GameListModel* m_model = nullptr;
    QSortFilterProxyModel* m_proxyModel = nullptr;
    QTableView* m_tableView = nullptr;
    GameIconDelegate* m_iconDelegate = nullptr;
    GameStatusDelegate* m_statusDelegate = nullptr;
    bool m_showHidden = false;
};
