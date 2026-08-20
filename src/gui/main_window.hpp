// SPDX-FileCopyrightText: 2024 RPCS4 Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QMainWindow>
#include <QStackedWidget>
#include <QToolBar>
#include <QActionGroup>
#include <QLabel>
#include <QLineEdit>
#include <QProgressDialog>
#include <QList>

#include "util/game_info.hpp"
#include "util/config.hpp"

class GameListWidget;
class GameGridView;
class QSortFilterProxyModel;

// ============================================================================
// MainWindow - The primary application window for RPCS4
// ============================================================================
//
// This class orchestrates all UI components: menu bar, toolbar, game list
// (list/grid views), and status bar. It connects the GUI to the
// EmulatorController and EmuSettings singletons.
//
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent* event) override;
    void showEvent(QShowEvent* event) override;

private slots:
    // File menu
    void onBootGameFile();
    void onInstallPackage();
    void onInstallFirmware();
    void onInstallAddon();
    void onOpenInstallDirectory();
    void onOpenUserDirectory();

    // View menu
    void onSetListView();
    void onSetGridView();
    void onSetCompactView();
    void onSortByName();
    void onSortBySerial();
    void onSortByVersion();
    void onSortByLastPlayed();
    void onSortByPlayTime();
    void onToggleHiddenGames(bool checked);
    void onToggleToolbar(bool checked);
    void onToggleStatusBar(bool checked);
    void onRefreshGames();

    // Configuration menu
    void onCpuSettings();
    void onGpuSettings();
    void onAudioSettings();
    void onInputSettings();
    void onNetworkSettings();
    void onSystemSettings();
    void onAdvancedSettings();
    void onSaveConfiguration();
    void onCreateCustomConfig();

    // Manage menu
    void onGameDataManagement();
    void onUpdateManagement();
    void onDlcManagement();
    void onUserManagement();

    // Utilities menu
    void onShowLogWindow();
    void onTogglePerformanceOverlay(bool checked);
    void onCheckForUpdates();

    // Help menu
    void onAbout();
    void onCheckCompatibility();
    void onVisitGitHub();
    void onAboutQt();

    // Toolbar
    void onBootSelectedGame();
    void onStopGame();

    // Game list signals
    void onGameDoubleClicked(const GameInfo& game);
    void onGameSelected(const GameInfo* game);
    void onGameContextMenu(const QPoint& pos, const GameInfo& game);

    // Context menu actions
    void onCtxBoot();
    void onCtxBootWithCustomSettings();
    void onCtxCreateCustomConfig();
    void onCtxEditCustomConfig();
    void onCtxResetCustomConfig();
    void onCtxCopyConfiguration();
    void onCtxCreateDesktopShortcut();
    void onCtxOpenInstallDir();
    void onCtxOpenSaveDataDir();
    void onCtxOpenTrophyDir();
    void onCtxOpenShaderCacheDir();
    void onCtxManageGameData();
    void onCtxManageUpdates();
    void onCtxManageDlc();
    void onCtxRemoveGame();
    void onCtxToggleHideGame();

    // Emulator signals
    void onGameStarted(const QString& title, const QString& serial);
    void onGameStopped();
    void onGameCrashed(const QString& error);
    void onStatusUpdate(const QString& message);
    void onPerformanceUpdate(double fps, double frameTime, double cpu, double gpu, double vram);

    // Search
    void onSearchTextChanged(const QString& text);

private:
    void setupUi();
    void setupMenuBar();
    void setupToolbar();
    void setupCentralWidget();
    void setupStatusBar();
    void setupConnections();
    void loadStylesheet();
    void restoreWindowGeometry();
    void applySettingsToUi();

    // Game scanning
    void scanGames();

    // UI state
    void updateBootStopButtonState();
    void setGameListEnabled(bool enabled);

    // Helper to show a not-yet-implemented message
    void showNotImplemented(const QString& feature);

    // Context menu
    QMenu* createContextMenu(const GameInfo& game);

    // Member variables ----------------------------------------------------

    // Central widget
    QStackedWidget* m_centralStack = nullptr;
    GameListWidget* m_gameListWidget = nullptr;
    GameGridView* m_gameGridView = nullptr;

    // Game data
    QList<GameInfo> m_allGames;
    GameInfo m_currentContextGame;

    // Menu bar actions
    QActionGroup* m_viewModeGroup = nullptr;
    QActionGroup* m_sortColumnGroup = nullptr;

    // View menu checkable actions
    QAction* m_actListView = nullptr;
    QAction* m_actGridView = nullptr;
    QAction* m_actCompactView = nullptr;
    QAction* m_actShowHidden = nullptr;
    QAction* m_actShowToolbar = nullptr;
    QAction* m_actShowStatusBar = nullptr;

    // Sort actions
    QAction* m_actSortName = nullptr;
    QAction* m_actSortSerial = nullptr;
    QAction* m_actSortVersion = nullptr;
    QAction* m_actSortLastPlayed = nullptr;
    QAction* m_actSortPlayTime = nullptr;

    // Toolbar actions
    QAction* m_actBoot = nullptr;
    QAction* m_actStop = nullptr;
    QAction* m_actRefresh = nullptr;
    QAction* m_actInstall = nullptr;
    QAction* m_actSettings = nullptr;

    // Search
    QLineEdit* m_searchBox = nullptr;

    // Status bar labels
    QLabel* m_statusGamesLabel = nullptr;
    QLabel* m_statusFpsLabel = nullptr;
    QLabel* m_statusCpuLabel = nullptr;
    QLabel* m_statusGpuLabel = nullptr;

    // Emulation state
    bool m_isGameRunning = false;
    bool m_hasSelectedGame = false;
};
