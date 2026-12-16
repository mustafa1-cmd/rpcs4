// SPDX-FileCopyrightText: 2024 RPCS4 Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "gui/main_window.hpp"
#include "core/Emulator.hpp"
#include "gui/dialogs/about_dialog.hpp"
#include "gui/dialogs/firmware_install_dialog.hpp"
#include "gui/dialogs/log_window.hpp"
#include "gui/dialogs/pkg_install_dialog.hpp"
#include "gui/game_list/game_grid_view.hpp"
#include "gui/game_list/game_list_widget.hpp"

#include <QActionGroup>
#include <QApplication>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QProgressDialog>
#include <QScreen>
#include <QStandardPaths>
#include <QStatusBar>
#include <QStyle>
#include <QStyleFactory>
#include <QTextStream>
#include <QTimer>
#include <QToolBar>
#include <QUrl>
#include <QVBoxLayout>
#include <QWindow>

#ifdef Q_OS_WIN
// clang-format off
#include <windows.h>
#include <shellapi.h>
// clang-format on
#endif

// ============================================================================
// Construction
// ============================================================================

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
  setupUi();
  setupConnections();
  loadStylesheet();
  restoreWindowGeometry();
  applySettingsToUi();

  // Initial game scan after window is shown
  QTimer::singleShot(100, this, &MainWindow::scanGames);
}

MainWindow::~MainWindow() {
  auto &settings = EmuSettings::instance();
  // Combine geometry and state into one base64 string for storage
  QByteArray geoData = QMainWindow::saveGeometry();
  QByteArray stateData = QMainWindow::saveState();
  QByteArray combined = geoData + '\0' + stateData;
  settings.setWindowGeometry(QString::fromLatin1(combined.toBase64()));
  settings.save();
}

// ============================================================================
// Event overrides
// ============================================================================

void MainWindow::closeEvent(QCloseEvent *event) {
  if (m_isGameRunning) {
    auto result = QMessageBox::question(
        this, QStringLiteral("Game Running"),
        QStringLiteral(
            "A game is currently running. Are you sure you want to exit?\n"
            "The emulation will be stopped."),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);

    if (result == QMessageBox::No) {
      event->ignore();
      return;
    }

    EmulatorController::instance().stop();
  }

  // Save window geometry and state
  auto &settings = EmuSettings::instance();
  QByteArray geoData = QMainWindow::saveGeometry();
  QByteArray stateData = QMainWindow::saveState();
  QByteArray combined = geoData + '\0' + stateData;
  settings.setWindowGeometry(QString::fromLatin1(combined.toBase64()));
  settings.save();

  event->accept();
}

void MainWindow::showEvent(QShowEvent *event) { QMainWindow::showEvent(event); }

// ============================================================================
// UI Setup
// ============================================================================

void MainWindow::setupUi() {
  setWindowTitle(QStringLiteral("RPCS4"));
  setMinimumSize(1024, 600);
  resize(1280, 720);

  // Try to load application icon
  QIcon appIcon;
  appIcon.addFile(QStringLiteral(":/icons/app.png"));
  if (appIcon.isNull()) {
    // Create a fallback icon from the style
    appIcon = style()->standardIcon(QStyle::SP_ComputerIcon);
  }
  setWindowIcon(appIcon);

  setupMenuBar();
  setupToolbar();
  setupCentralWidget();
  setupStatusBar();
}

// ============================================================================
// Menu Bar Setup
// ============================================================================

void MainWindow::setupMenuBar() {
  auto *menuBar = this->menuBar();

  // ------------------------------------------------------------------
  // File Menu
  // ------------------------------------------------------------------
  auto *fileMenu = menuBar->addMenu(QStringLiteral("&File"));

  auto *actBoot = fileMenu->addAction(QStringLiteral("Boot Game..."));
  actBoot->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_B));
  actBoot->setStatusTip(
      QStringLiteral("Boot a game from a folder or ELF file"));
  connect(actBoot, &QAction::triggered, this, &MainWindow::onBootGameFile);

  auto *actInstallPkg =
      fileMenu->addAction(QStringLiteral("Install Package (.pkg)..."));
  actInstallPkg->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_I));
  actInstallPkg->setStatusTip(QStringLiteral("Install a .pkg game package"));
  connect(actInstallPkg, &QAction::triggered, this,
          &MainWindow::onInstallPackage);

  auto *actInstallFw =
      fileMenu->addAction(QStringLiteral("Install Firmware..."));
  actInstallFw->setStatusTip(
      QStringLiteral("Install PS4 firmware from a .pkg file"));
  connect(actInstallFw, &QAction::triggered, this,
          &MainWindow::onInstallFirmware);

  auto *actInstallAddon =
      fileMenu->addAction(QStringLiteral("Install Add-on..."));
  actInstallAddon->setStatusTip(
      QStringLiteral("Install DLC or add-on content"));
  connect(actInstallAddon, &QAction::triggered, this,
          &MainWindow::onInstallAddon);

  fileMenu->addSeparator();

  auto *actOpenInstallDir =
      fileMenu->addAction(QStringLiteral("Open Install Directory"));
  actOpenInstallDir->setStatusTip(
      QStringLiteral("Open the game installation directory in file manager"));
  connect(actOpenInstallDir, &QAction::triggered, this,
          &MainWindow::onOpenInstallDirectory);

  auto *actOpenUserDir =
      fileMenu->addAction(QStringLiteral("Open User Directory"));
  actOpenUserDir->setStatusTip(
      QStringLiteral("Open the user data directory in file manager"));
  connect(actOpenUserDir, &QAction::triggered, this,
          &MainWindow::onOpenUserDirectory);

  fileMenu->addSeparator();

  auto *actExit = fileMenu->addAction(QStringLiteral("Exit"));
  actExit->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_Q));
  actExit->setMenuRole(QAction::QuitRole);
  actExit->setStatusTip(QStringLiteral("Exit RPCS4"));
  connect(actExit, &QAction::triggered, this, &QMainWindow::close);

  // ------------------------------------------------------------------
  // View Menu
  // ------------------------------------------------------------------
  auto *viewMenu = menuBar->addMenu(QStringLiteral("&View"));

  // View mode sub-menu
  auto *viewModeMenu = viewMenu->addMenu(QStringLiteral("Game List View"));

  m_viewModeGroup = new QActionGroup(this);
  m_viewModeGroup->setExclusive(true);

  m_actListView = viewModeMenu->addAction(QStringLiteral("List View"));
  m_actListView->setCheckable(true);
  m_actListView->setShortcut(QKeySequence(Qt::Key_F5));
  m_actListView->setStatusTip(QStringLiteral("Display games as a list"));
  m_actListView->setActionGroup(m_viewModeGroup);
  connect(m_actListView, &QAction::triggered, this, &MainWindow::onSetListView);

  m_actGridView = viewModeMenu->addAction(QStringLiteral("Grid View"));
  m_actGridView->setCheckable(true);
  m_actGridView->setShortcut(QKeySequence(Qt::Key_F6));
  m_actGridView->setStatusTip(
      QStringLiteral("Display games as a grid of cover art cards"));
  m_actGridView->setActionGroup(m_viewModeGroup);
  connect(m_actGridView, &QAction::triggered, this, &MainWindow::onSetGridView);

  m_actCompactView = viewModeMenu->addAction(QStringLiteral("Compact View"));
  m_actCompactView->setCheckable(true);
  m_actCompactView->setShortcut(QKeySequence(Qt::Key_F7));
  m_actCompactView->setStatusTip(
      QStringLiteral("Display games in a compact list"));
  m_actCompactView->setActionGroup(m_viewModeGroup);
  connect(m_actCompactView, &QAction::triggered, this,
          &MainWindow::onSetCompactView);

  viewMenu->addSeparator();

  // Sort by sub-menu
  auto *sortMenu = viewMenu->addMenu(QStringLiteral("Sort By"));

  m_sortColumnGroup = new QActionGroup(this);
  m_sortColumnGroup->setExclusive(true);

  m_actSortName = sortMenu->addAction(QStringLiteral("Name"));
  m_actSortName->setCheckable(true);
  m_actSortName->setChecked(true);
  m_actSortName->setActionGroup(m_sortColumnGroup);
  connect(m_actSortName, &QAction::triggered, this, &MainWindow::onSortByName);

  m_actSortSerial = sortMenu->addAction(QStringLiteral("Serial"));
  m_actSortSerial->setCheckable(true);
  m_actSortSerial->setActionGroup(m_sortColumnGroup);
  connect(m_actSortSerial, &QAction::triggered, this,
          &MainWindow::onSortBySerial);

  m_actSortVersion = sortMenu->addAction(QStringLiteral("Version"));
  m_actSortVersion->setCheckable(true);
  m_actSortVersion->setActionGroup(m_sortColumnGroup);
  connect(m_actSortVersion, &QAction::triggered, this,
          &MainWindow::onSortByVersion);

  m_actSortLastPlayed = sortMenu->addAction(QStringLiteral("Last Played"));
  m_actSortLastPlayed->setCheckable(true);
  m_actSortLastPlayed->setActionGroup(m_sortColumnGroup);
  connect(m_actSortLastPlayed, &QAction::triggered, this,
          &MainWindow::onSortByLastPlayed);

  m_actSortPlayTime = sortMenu->addAction(QStringLiteral("Play Time"));
  m_actSortPlayTime->setCheckable(true);
  m_actSortPlayTime->setActionGroup(m_sortColumnGroup);
  connect(m_actSortPlayTime, &QAction::triggered, this,
          &MainWindow::onSortByPlayTime);

  viewMenu->addSeparator();

  m_actShowHidden = viewMenu->addAction(QStringLiteral("Show Hidden Games"));
  m_actShowHidden->setCheckable(true);
  m_actShowHidden->setStatusTip(
      QStringLiteral("Show games that have been hidden"));
  connect(m_actShowHidden, &QAction::toggled, this,
          &MainWindow::onToggleHiddenGames);

  m_actShowToolbar = viewMenu->addAction(QStringLiteral("Show Toolbar"));
  m_actShowToolbar->setCheckable(true);
  m_actShowToolbar->setChecked(true);
  m_actShowToolbar->setStatusTip(
      QStringLiteral("Toggle the main toolbar visibility"));
  connect(m_actShowToolbar, &QAction::toggled, this,
          &MainWindow::onToggleToolbar);

  m_actShowStatusBar = viewMenu->addAction(QStringLiteral("Show Status Bar"));
  m_actShowStatusBar->setCheckable(true);
  m_actShowStatusBar->setChecked(true);
  m_actShowStatusBar->setStatusTip(
      QStringLiteral("Toggle the status bar visibility"));
  connect(m_actShowStatusBar, &QAction::toggled, this,
          &MainWindow::onToggleStatusBar);

  viewMenu->addSeparator();

  auto *actRefresh = viewMenu->addAction(QStringLiteral("Refresh"));
  actRefresh->setShortcuts(
      {QKeySequence(Qt::Key_F5), QKeySequence(Qt::CTRL | Qt::Key_R)});
  actRefresh->setStatusTip(QStringLiteral("Rescan the game directories"));
  connect(actRefresh, &QAction::triggered, this, &MainWindow::onRefreshGames);

  // ------------------------------------------------------------------
  // Configuration Menu
  // ------------------------------------------------------------------
  auto *configMenu = menuBar->addMenu(QStringLiteral("&Configuration"));

  auto *actCpu = configMenu->addAction(QStringLiteral("CPU Settings..."));
  actCpu->setStatusTip(QStringLiteral("Configure CPU emulation settings"));
  connect(actCpu, &QAction::triggered, this, &MainWindow::onCpuSettings);

  auto *actGpu = configMenu->addAction(QStringLiteral("GPU Settings..."));
  actGpu->setStatusTip(QStringLiteral("Configure GPU and rendering settings"));
  connect(actGpu, &QAction::triggered, this, &MainWindow::onGpuSettings);

  auto *actAudio = configMenu->addAction(QStringLiteral("Audio Settings..."));
  actAudio->setStatusTip(QStringLiteral("Configure audio output settings"));
  connect(actAudio, &QAction::triggered, this, &MainWindow::onAudioSettings);

  auto *actInput =
      configMenu->addAction(QStringLiteral("Input / Controllers..."));
  actInput->setStatusTip(
      QStringLiteral("Configure controller and input settings"));
  connect(actInput, &QAction::triggered, this, &MainWindow::onInputSettings);

  auto *actNetwork =
      configMenu->addAction(QStringLiteral("Network Settings..."));
  actNetwork->setStatusTip(QStringLiteral("Configure network settings"));
  connect(actNetwork, &QAction::triggered, this,
          &MainWindow::onNetworkSettings);

  auto *actSystem = configMenu->addAction(QStringLiteral("System Settings..."));
  actSystem->setStatusTip(QStringLiteral("Configure system settings"));
  connect(actSystem, &QAction::triggered, this, &MainWindow::onSystemSettings);

  auto *actAdvanced =
      configMenu->addAction(QStringLiteral("Advanced Settings..."));
  actAdvanced->setStatusTip(
      QStringLiteral("Configure advanced emulation settings"));
  connect(actAdvanced, &QAction::triggered, this,
          &MainWindow::onAdvancedSettings);

  configMenu->addSeparator();

  auto *actSave = configMenu->addAction(QStringLiteral("Save Configuration"));
  actSave->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_S));
  actSave->setStatusTip(QStringLiteral("Save all configuration settings"));
  connect(actSave, &QAction::triggered, this, &MainWindow::onSaveConfiguration);

  configMenu->addSeparator();

  auto *actCustomConfig = configMenu->addAction(
      QStringLiteral("Create Custom Configuration for Current Game"));
  actCustomConfig->setStatusTip(
      QStringLiteral("Create a per-game custom configuration"));
  connect(actCustomConfig, &QAction::triggered, this,
          &MainWindow::onCreateCustomConfig);

  // ------------------------------------------------------------------
  // Manage Menu
  // ------------------------------------------------------------------
  auto *manageMenu = menuBar->addMenu(QStringLiteral("&Manage"));

  auto *actGameData =
      manageMenu->addAction(QStringLiteral("Game Data Management..."));
  actGameData->setStatusTip(QStringLiteral("Manage game data and caches"));
  connect(actGameData, &QAction::triggered, this,
          &MainWindow::onGameDataManagement);

  auto *actUpdates =
      manageMenu->addAction(QStringLiteral("Update Management..."));
  actUpdates->setStatusTip(QStringLiteral("Manage game updates"));
  connect(actUpdates, &QAction::triggered, this,
          &MainWindow::onUpdateManagement);

  auto *actDlc = manageMenu->addAction(QStringLiteral("DLC Management..."));
  actDlc->setStatusTip(QStringLiteral("Manage downloaded content"));
  connect(actDlc, &QAction::triggered, this, &MainWindow::onDlcManagement);

  manageMenu->addSeparator();

  auto *actUsers = manageMenu->addAction(QStringLiteral("User Management..."));
  actUsers->setStatusTip(QStringLiteral("Manage user profiles"));
  connect(actUsers, &QAction::triggered, this, &MainWindow::onUserManagement);

  // ------------------------------------------------------------------
  // Utilities Menu
  // ------------------------------------------------------------------
  auto *utilMenu = menuBar->addMenu(QStringLiteral("&Utilities"));

  auto *actLog = utilMenu->addAction(QStringLiteral("Log Window"));
  actLog->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_L));
  actLog->setStatusTip(QStringLiteral("Open the log window"));
  connect(actLog, &QAction::triggered, this, &MainWindow::onShowLogWindow);

  auto *actPerfOverlay =
      utilMenu->addAction(QStringLiteral("Performance Overlay"));
  actPerfOverlay->setCheckable(true);
  actPerfOverlay->setStatusTip(
      QStringLiteral("Toggle the on-screen performance overlay"));
  connect(actPerfOverlay, &QAction::toggled, this,
          &MainWindow::onTogglePerformanceOverlay);

  utilMenu->addSeparator();

  auto *actCheckUpdates =
      utilMenu->addAction(QStringLiteral("Check for Updates"));
  actCheckUpdates->setStatusTip(
      QStringLiteral("Check for newer versions of RPCS4"));
  connect(actCheckUpdates, &QAction::triggered, this,
          &MainWindow::onCheckForUpdates);

  // ------------------------------------------------------------------
  // Help Menu
  // ------------------------------------------------------------------
  auto *helpMenu = menuBar->addMenu(QStringLiteral("&Help"));

  auto *actAbout = helpMenu->addAction(QStringLiteral("About RPCS4..."));
  actAbout->setMenuRole(QAction::AboutRole);
  actAbout->setStatusTip(QStringLiteral("Show information about RPCS4"));
  connect(actAbout, &QAction::triggered, this, &MainWindow::onAbout);

  auto *actCompat =
      helpMenu->addAction(QStringLiteral("Check for Compatibility Updates"));
  actCompat->setStatusTip(
      QStringLiteral("Check online for game compatibility status updates"));
  connect(actCompat, &QAction::triggered, this,
          &MainWindow::onCheckCompatibility);

  auto *actGitHub =
      helpMenu->addAction(QStringLiteral("Visit GitHub Repository"));
  actGitHub->setStatusTip(
      QStringLiteral("Open the RPCS4 GitHub repository in your browser"));
  connect(actGitHub, &QAction::triggered, this, &MainWindow::onVisitGitHub);

  helpMenu->addSeparator();

  auto *actAboutQt = helpMenu->addAction(QStringLiteral("About Qt..."));
  actAboutQt->setMenuRole(QAction::AboutQtRole);
  actAboutQt->setStatusTip(QStringLiteral("Show information about Qt"));
  connect(actAboutQt, &QAction::triggered, this, &MainWindow::onAboutQt);
}

// ============================================================================
// Toolbar Setup
// ============================================================================

void MainWindow::setupToolbar() {
  m_actBoot = new QAction(this);
  m_actBoot->setText(QStringLiteral("Boot"));
  m_actBoot->setIcon(style()->standardIcon(QStyle::SP_MediaPlay));
  m_actBoot->setToolTip(QStringLiteral("Boot selected game"));
  m_actBoot->setEnabled(false);
  m_actBoot->setObjectName(QStringLiteral("bootButton"));
  connect(m_actBoot, &QAction::triggered, this,
          &MainWindow::onBootSelectedGame);

  m_actStop = new QAction(this);
  m_actStop->setText(QStringLiteral("Stop"));
  m_actStop->setIcon(style()->standardIcon(QStyle::SP_MediaStop));
  m_actStop->setToolTip(QStringLiteral("Stop current game"));
  m_actStop->setEnabled(false);
  m_actStop->setObjectName(QStringLiteral("stopButton"));
  connect(m_actStop, &QAction::triggered, this, &MainWindow::onStopGame);

  m_actRefresh = new QAction(this);
  m_actRefresh->setText(QStringLiteral("Refresh"));
  m_actRefresh->setIcon(style()->standardIcon(QStyle::SP_BrowserReload));
  m_actRefresh->setToolTip(QStringLiteral("Refresh game list"));
  connect(m_actRefresh, &QAction::triggered, this, &MainWindow::onRefreshGames);

  m_actInstall = new QAction(this);
  m_actInstall->setText(QStringLiteral("Install"));
  m_actInstall->setIcon(style()->standardIcon(QStyle::SP_DialogOpenButton));
  m_actInstall->setToolTip(QStringLiteral("Install package (.pkg)"));
  connect(m_actInstall, &QAction::triggered, this,
          &MainWindow::onInstallPackage);

  m_actSettings = new QAction(this);
  m_actSettings->setText(QStringLiteral("Settings"));
  m_actSettings->setIcon(
      style()->standardIcon(QStyle::SP_FileDialogDetailedView));
  m_actSettings->setToolTip(QStringLiteral("Open settings"));
  connect(m_actSettings, &QAction::triggered, this, &MainWindow::onGpuSettings);

  auto *toolBar = addToolBar(QStringLiteral("Main Toolbar"));
  toolBar->setMovable(false);
  toolBar->setFloatable(false);
  toolBar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
  toolBar->setObjectName(QStringLiteral("mainToolBar"));
  toolBar->setIconSize(QSize(20, 20));

  toolBar->addAction(m_actBoot);
  toolBar->addAction(m_actStop);
  toolBar->addAction(m_actRefresh);
  toolBar->addAction(m_actInstall);
  toolBar->addAction(m_actSettings);

  // Stretchable spacer
  auto *spacer = new QWidget(toolBar);
  spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
  spacer->setVisible(true);
  toolBar->addWidget(spacer);

  // Search box
  m_searchBox = new QLineEdit(toolBar);
  m_searchBox->setPlaceholderText(QStringLiteral("Search games..."));
  m_searchBox->setClearButtonEnabled(true);
  m_searchBox->setMaximumWidth(300);
  m_searchBox->setMinimumWidth(180);
  m_searchBox->setStatusTip(
      QStringLiteral("Search games by title, serial, or other fields"));
  toolBar->addWidget(m_searchBox);
}

// ============================================================================
// Central Widget Setup
// ============================================================================

void MainWindow::setupCentralWidget() {
  m_centralStack = new QStackedWidget(this);

  // Create the list view widget
  m_gameListWidget = new GameListWidget(this);
  m_centralStack->addWidget(m_gameListWidget);

  // Create the grid view widget
  m_gameGridView = new GameGridView(this);
  m_centralStack->addWidget(m_gameGridView);

  setCentralWidget(m_centralStack);
}

// ============================================================================
// Status Bar Setup
// ============================================================================

void MainWindow::setupStatusBar() {
  auto *statusBar = this->statusBar();

  m_statusGamesLabel = new QLabel(QStringLiteral("Games: 0"), this);
  m_statusGamesLabel->setContentsMargins(8, 0, 8, 0);
  statusBar->addPermanentWidget(m_statusGamesLabel);

  m_statusFpsLabel = new QLabel(QStringLiteral("FPS: 0.0"), this);
  m_statusFpsLabel->setContentsMargins(8, 0, 8, 0);
  statusBar->addPermanentWidget(m_statusFpsLabel);

  m_statusCpuLabel = new QLabel(QStringLiteral("CPU: 0%"), this);
  m_statusCpuLabel->setContentsMargins(8, 0, 8, 0);
  statusBar->addPermanentWidget(m_statusCpuLabel);

  m_statusGpuLabel = new QLabel(QStringLiteral("GPU: 0%"), this);
  m_statusGpuLabel->setContentsMargins(8, 0, 8, 0);
  statusBar->addPermanentWidget(m_statusGpuLabel);

  m_statusFrameTimeLabel =
      new QLabel(QStringLiteral("Frame: 0.0 ms"), this);
  m_statusFrameTimeLabel->setContentsMargins(8, 0, 8, 0);
  m_statusFrameTimeLabel->setToolTip(
      QStringLiteral("Average frame time in milliseconds"));
  statusBar->addPermanentWidget(m_statusFrameTimeLabel);

  statusBar->showMessage(QStringLiteral("Ready"));
}

// ============================================================================
// Connections
// ============================================================================

void MainWindow::setupConnections() {
  auto &emu = EmulatorController::instance();

  // Emulator signals
  connect(&emu, &EmulatorController::gameStarted, this,
          &MainWindow::onGameStarted);
  connect(&emu, &EmulatorController::gameStopped, this,
          &MainWindow::onGameStopped);
  connect(&emu, &EmulatorController::gameCrashed, this,
          &MainWindow::onGameCrashed);
  connect(&emu, &EmulatorController::statusUpdate, this,
          &MainWindow::onStatusUpdate);
  connect(&emu, &EmulatorController::performanceUpdate, this,
          &MainWindow::onPerformanceUpdate);

  // Game list double-click
  connect(m_gameListWidget, &GameListWidget::gameDoubleClicked, this,
          &MainWindow::onGameDoubleClicked);
  connect(m_gameGridView, &GameGridView::gameDoubleClicked, this,
          &MainWindow::onGameDoubleClicked);

  // Game list selection
  connect(m_gameListWidget, &GameListWidget::gameSelected, this,
          &MainWindow::onGameSelected);
  connect(m_gameGridView, &GameGridView::gameSelected, this,
          &MainWindow::onGameSelected);

  // Game list context menus
  connect(m_gameListWidget, &GameListWidget::contextMenuRequested, this,
          &MainWindow::onGameContextMenu);
  connect(m_gameGridView, &GameGridView::contextMenuRequested, this,
          &MainWindow::onGameContextMenu);

  // Search box
  connect(m_searchBox, &QLineEdit::textChanged, this,
          &MainWindow::onSearchTextChanged);
}

// ============================================================================
// Stylesheet
// ============================================================================

void MainWindow::loadStylesheet() {
  QFile styleFile(QStringLiteral(":/styles/dark_theme.qss"));
  if (styleFile.exists() &&
      styleFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
    QString styleSheet = QString::fromUtf8(styleFile.readAll());
    qApp->setStyleSheet(styleSheet);
    styleFile.close();
  }
}

// ============================================================================
// Geometry Restore
// ============================================================================

void MainWindow::restoreWindowGeometry() {
  auto &settings = EmuSettings::instance();
  QString savedState = settings.windowGeometry();
  if (!savedState.isEmpty()) {
    // The stored string is a base64-encoded QByteArray containing
    // both the window geometry and the widget state, separated by a null byte.
    QByteArray allData = QByteArray::fromBase64(savedState.toLocal8Bit());
    int sep = allData.indexOf('\0');
    if (sep > 0) {
      QByteArray geoData = allData.left(sep);
      QByteArray stateData = allData.mid(sep + 1);
      restoreGeometry(geoData);
      restoreState(stateData);
    } else {
      // Legacy: treat as just state
      restoreState(allData);
    }
  }

  // Center on screen if no saved geometry was applied
  if (auto *screen = this->screen()) {
    QRect screenGeo = screen->availableGeometry();
    QRect windowGeo = geometry();
    if (!screenGeo.contains(windowGeo)) {
      windowGeo.moveCenter(screenGeo.center());
      setGeometry(windowGeo);
    }
  }
}

// ============================================================================
// Apply Settings to UI
// ============================================================================

void MainWindow::applySettingsToUi() {
  auto &settings = EmuSettings::instance();

  // View mode
  switch (settings.gameViewMode()) {
  case EmuSettings::GameViewMode::Grid:
    m_actGridView->setChecked(true);
    onSetGridView();
    break;
  case EmuSettings::GameViewMode::Compact:
    m_actCompactView->setChecked(true);
    onSetCompactView();
    break;
  case EmuSettings::GameViewMode::List:
  default:
    m_actListView->setChecked(true);
    onSetListView();
    break;
  }

  // Sort column
  switch (settings.sortColumn()) {
  case EmuSettings::SortColumn::Serial:
    m_actSortSerial->setChecked(true);
    onSortBySerial();
    break;
  case EmuSettings::SortColumn::Version:
    m_actSortVersion->setChecked(true);
    onSortByVersion();
    break;
  case EmuSettings::SortColumn::LastPlayed:
    m_actSortLastPlayed->setChecked(true);
    onSortByLastPlayed();
    break;
  case EmuSettings::SortColumn::PlayTime:
    m_actSortPlayTime->setChecked(true);
    onSortByPlayTime();
    break;
  case EmuSettings::SortColumn::Name:
  default:
    m_actSortName->setChecked(true);
    break;
  }

  // Toggle states
  m_actShowHidden->setChecked(settings.showHiddenGames());
  m_actShowToolbar->setChecked(settings.showToolbar());
  m_actShowStatusBar->setChecked(settings.showStatusBar());
}

// ============================================================================
// Game Scanning
// ============================================================================

void MainWindow::scanGames() {
  auto &settings = EmuSettings::instance();
  QString installDir = settings.gameInstallDir();

  if (installDir.isEmpty()) {
    // First-time setup: ask user for game directory
    QString dir = QFileDialog::getExistingDirectory(
        this, QStringLiteral("Select Game Installation Directory"),
        QStandardPaths::writableLocation(QStandardPaths::HomeLocation),
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);

    if (dir.isEmpty()) {
      statusBar()->showMessage(QStringLiteral("No game directory selected"));
      return;
    }

    settings.setGameInstallDir(dir);
    settings.save();
    installDir = dir;
  }

  // Show progress dialog
  QProgressDialog progress(QStringLiteral("Scanning game directories..."),
                           QStringLiteral("Cancel"), 0, 100, this);
  progress.setWindowTitle(QStringLiteral("Scanning Games"));
  progress.setWindowModality(Qt::WindowModal);
  progress.setMinimumDuration(500);
  progress.setValue(10);

  qApp->processEvents();

  // Perform the scan
  m_allGames = scanGamesDirectory(installDir);

  progress.setValue(80);
  qApp->processEvents();

  // Filter hidden games if needed
  QList<GameInfo> visibleGames;
  for (const auto &game : m_allGames) {
    if (settings.showHiddenGames() || !game.is_hidden) {
      visibleGames.append(game);
    }
  }

  // Update both views
  m_gameListWidget->setGames(visibleGames);
  m_gameGridView->setGames(visibleGames);

  // Update game count in status bar
  m_statusGamesLabel->setText(
      QStringLiteral("Games: %1").arg(visibleGames.size()));

  // Re-apply current search filter
  if (!m_searchBox->text().isEmpty()) {
    m_gameListWidget->setFilterText(m_searchBox->text());
    m_gameGridView->setFilterText(m_searchBox->text());
  }

  progress.setValue(100);

  statusBar()->showMessage(QStringLiteral("Found %1 game(s) in %2")
                               .arg(visibleGames.size())
                               .arg(installDir));
}

// ============================================================================
// UI State Helpers
// ============================================================================

void MainWindow::updateBootStopButtonState() {
  m_actBoot->setEnabled(m_hasSelectedGame && !m_isGameRunning);
  m_actStop->setEnabled(m_isGameRunning);
}

void MainWindow::setGameListEnabled(bool enabled) {
  m_gameListWidget->setEnabled(enabled);
  m_gameGridView->setEnabled(enabled);
  m_searchBox->setEnabled(enabled);
  m_actBoot->setEnabled(enabled && m_hasSelectedGame);
  m_actRefresh->setEnabled(enabled);
  m_actInstall->setEnabled(enabled);
}

// ============================================================================
// File Menu Slots
// ============================================================================

void MainWindow::onBootGameFile() {
  if (m_isGameRunning) {
    QMessageBox::warning(
        this, QStringLiteral("Game Running"),
        QStringLiteral("A game is already running. Stop it first."));
    return;
  }

  QString path = QFileDialog::getExistingDirectory(
      this, QStringLiteral("Select Game Directory"),
      EmuSettings::instance().gameInstallDir(), QFileDialog::ShowDirsOnly);

  if (!path.isEmpty()) {
    EmulatorController::instance().bootGame(path);
  }
}

void MainWindow::onInstallPackage() {
  PkgInstallDialog dialog(this);
  if (dialog.exec() == QDialog::Accepted) {
    statusBar()->showMessage(QStringLiteral("Package installed successfully"),
                             5000);
    scanGames();
  }
}

void MainWindow::onInstallFirmware() {
  FirmwareInstallDialog dialog(this);
  dialog.exec();
}

void MainWindow::onInstallAddon() {
  QString filePath = QFileDialog::getOpenFileName(
      this, QStringLiteral("Install Add-on"),
      QStandardPaths::writableLocation(QStandardPaths::HomeLocation),
      QStringLiteral("PKG Files (*.pkg);;All Files (*)"));

  if (!filePath.isEmpty()) {
    showNotImplemented("Add-on Installation");
  }
}

void MainWindow::onOpenInstallDirectory() {
  QString dir = EmuSettings::instance().gameInstallDir();
  if (dir.isEmpty()) {
    QMessageBox::information(
        this, QStringLiteral("No Directory Set"),
        QStringLiteral("No game install directory has been configured."));
    return;
  }
  QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
}

void MainWindow::onOpenUserDirectory() {
  QString dir = EmuSettings::instance().userDataDir();
  if (dir.isEmpty()) {
    QMessageBox::information(
        this, QStringLiteral("No Directory"),
        QStringLiteral("User data directory not available."));
    return;
  }
  QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
}

// ============================================================================
// View Menu Slots
// ============================================================================

void MainWindow::onSetListView() {
  // Restore all columns when switching from compact view
  m_gameListWidget->setColumnHidden(GameListModel::ColIcon, false);
  m_gameListWidget->setColumnHidden(GameListModel::ColFirmware, false);
  m_gameListWidget->setColumnHidden(GameListModel::ColStatus, false);
  m_gameListWidget->setColumnHidden(GameListModel::ColPlayTime, false);
  m_centralStack->setCurrentIndex(0);
  EmuSettings::instance().setGameViewMode(EmuSettings::GameViewMode::List);
  EmuSettings::instance().save();
}

void MainWindow::onSetGridView() {
  m_centralStack->setCurrentIndex(1);
  EmuSettings::instance().setGameViewMode(EmuSettings::GameViewMode::Grid);
  EmuSettings::instance().save();
}

void MainWindow::onSetCompactView() {
  // Compact view uses the list widget but with fewer columns visible
  m_centralStack->setCurrentIndex(0);
  m_gameListWidget->setColumnHidden(GameListModel::ColIcon, true);
  m_gameListWidget->setColumnHidden(GameListModel::ColFirmware, true);
  m_gameListWidget->setColumnHidden(GameListModel::ColStatus, true);
  m_gameListWidget->setColumnHidden(GameListModel::ColPlayTime, true);
  EmuSettings::instance().setGameViewMode(EmuSettings::GameViewMode::Compact);
  EmuSettings::instance().save();
}

void MainWindow::onSortByName() {
  m_gameListWidget->sortByColumn(GameListModel::ColTitle, Qt::AscendingOrder);
  EmuSettings::instance().setSortColumn(EmuSettings::SortColumn::Name);
  EmuSettings::instance().setSortOrder(Qt::AscendingOrder);
  EmuSettings::instance().save();
}

void MainWindow::onSortBySerial() {
  m_gameListWidget->sortByColumn(GameListModel::ColSerial, Qt::AscendingOrder);
  EmuSettings::instance().setSortColumn(EmuSettings::SortColumn::Serial);
  EmuSettings::instance().setSortOrder(Qt::AscendingOrder);
  EmuSettings::instance().save();
}

void MainWindow::onSortByVersion() {
  m_gameListWidget->sortByColumn(GameListModel::ColVersion,
                                 Qt::DescendingOrder);
  EmuSettings::instance().setSortColumn(EmuSettings::SortColumn::Version);
  EmuSettings::instance().setSortOrder(Qt::DescendingOrder);
  EmuSettings::instance().save();
}

void MainWindow::onSortByLastPlayed() {
  m_gameListWidget->sortByColumn(GameListModel::ColLastPlayed,
                                 Qt::DescendingOrder);
  EmuSettings::instance().setSortColumn(EmuSettings::SortColumn::LastPlayed);
  EmuSettings::instance().setSortOrder(Qt::DescendingOrder);
  EmuSettings::instance().save();
}

void MainWindow::onSortByPlayTime() {
  m_gameListWidget->sortByColumn(GameListModel::ColPlayTime,
                                 Qt::DescendingOrder);
  EmuSettings::instance().setSortColumn(EmuSettings::SortColumn::PlayTime);
  EmuSettings::instance().setSortOrder(Qt::DescendingOrder);
  EmuSettings::instance().save();
}

void MainWindow::onToggleHiddenGames(bool checked) {
  EmuSettings::instance().setShowHiddenGames(checked);
  EmuSettings::instance().save();
  scanGames();
}

void MainWindow::onToggleToolbar(bool checked) {
  auto *tb = findChild<QToolBar *>(QStringLiteral("mainToolBar"));
  if (tb) {
    tb->setVisible(checked);
  }
  EmuSettings::instance().setShowToolbar(checked);
  EmuSettings::instance().save();
}

void MainWindow::onToggleStatusBar(bool checked) {
  statusBar()->setVisible(checked);
  EmuSettings::instance().setShowStatusBar(checked);
  EmuSettings::instance().save();
}

void MainWindow::onRefreshGames() {
  statusBar()->showMessage(QStringLiteral("Refreshing game list..."));
  qApp->processEvents();
  scanGames();
}

// ============================================================================
// Configuration Menu Slots
// ============================================================================

void MainWindow::onCpuSettings() { showNotImplemented("CPU Settings"); }
void MainWindow::onGpuSettings() { showNotImplemented("GPU Settings"); }
void MainWindow::onAudioSettings() { showNotImplemented("Audio Settings"); }
void MainWindow::onInputSettings() {
  showNotImplemented("Input/Controller Settings");
}
void MainWindow::onNetworkSettings() { showNotImplemented("Network Settings"); }
void MainWindow::onSystemSettings() { showNotImplemented("System Settings"); }
void MainWindow::onAdvancedSettings() {
  showNotImplemented("Advanced Settings");
}

void MainWindow::onSaveConfiguration() {
  EmuSettings::instance().save();
  statusBar()->showMessage(QStringLiteral("Configuration saved"), 3000);
}

void MainWindow::onCreateCustomConfig() {
  if (m_isGameRunning) {
    auto game = (m_centralStack->currentIndex() == 0)
                    ? m_gameListWidget->selectedGameCopy()
                    : m_gameGridView->selectedGameCopy();
    if (game.title_id.isEmpty()) {
      QMessageBox::information(
          this, QStringLiteral("No Game Selected"),
          QStringLiteral(
              "Select a game first to create a custom configuration."));
      return;
    }
    showNotImplemented(QStringLiteral("Custom Config for %1").arg(game.title));
  } else {
    QMessageBox::information(
        this, QStringLiteral("No Game Running"),
        QStringLiteral("Start a game first to create a custom configuration."));
  }
}

// ============================================================================
// Manage Menu Slots
// ============================================================================

void MainWindow::onGameDataManagement() {
  showNotImplemented("Game Data Management");
}
void MainWindow::onUpdateManagement() {
  showNotImplemented("Update Management");
}
void MainWindow::onDlcManagement() { showNotImplemented("DLC Management"); }
void MainWindow::onUserManagement() { showNotImplemented("User Management"); }

// ============================================================================
// Utilities Menu Slots
// ============================================================================

void MainWindow::onShowLogWindow() {
  static LogWindow *s_logWindow = nullptr;
  if (!s_logWindow) {
    s_logWindow = new LogWindow(this);
  }
  s_logWindow->show();
  s_logWindow->raise();
  s_logWindow->activateWindow();
}

void MainWindow::onTogglePerformanceOverlay(bool checked) {
  EmuSettings::instance().setPerformanceOverlay(checked);
  EmuSettings::instance().save();
  statusBar()->showMessage(checked
                               ? QStringLiteral("Performance overlay enabled")
                               : QStringLiteral("Performance overlay disabled"),
                           2000);
}

void MainWindow::onCheckForUpdates() { showNotImplemented("Update Checker"); }

// ============================================================================
// Help Menu Slots
// ============================================================================

void MainWindow::onAbout() {
  AboutDialog dialog(this);
  dialog.exec();
}

void MainWindow::onCheckCompatibility() {
  showNotImplemented("Compatibility Check");
}

void MainWindow::onVisitGitHub() {
  QDesktopServices::openUrl(
      QUrl(QStringLiteral("https://github.com/RPCS4/rpcs4")));
}

void MainWindow::onAboutQt() {
  QMessageBox::aboutQt(this, QStringLiteral("About Qt"));
}

// ============================================================================
// Toolbar Slots
// ============================================================================

void MainWindow::onBootSelectedGame() {
  if (m_isGameRunning) {
    QMessageBox::warning(
        this, QStringLiteral("Game Running"),
        QStringLiteral("A game is already running. Stop it first."));
    return;
  }

  GameInfo game = (m_centralStack->currentIndex() == 0)
                      ? m_gameListWidget->selectedGameCopy()
                      : m_gameGridView->selectedGameCopy();

  if (game.install_path.isEmpty()) {
    QMessageBox::information(this, QStringLiteral("No Game Selected"),
                             QStringLiteral("Select a game to boot."));
    return;
  }

  EmulatorController::instance().bootGame(game.install_path);
}

void MainWindow::onStopGame() { EmulatorController::instance().stop(); }

// ============================================================================
// Game List Signal Slots
// ============================================================================

void MainWindow::onGameDoubleClicked(const GameInfo &game) {
  if (m_isGameRunning) {
    QMessageBox::warning(
        this, QStringLiteral("Game Running"),
        QStringLiteral("A game is already running. Stop it first."));
    return;
  }
  if (!game.install_path.isEmpty()) {
    EmulatorController::instance().bootGame(game.install_path);
  }
}

void MainWindow::onGameSelected(const GameInfo *game) {
  m_hasSelectedGame = (game != nullptr);
  updateBootStopButtonState();

  if (game) {
    QString tip = QStringLiteral("%1 [%2]").arg(game->title, game->title_id);
    statusBar()->showMessage(tip);
  } else if (!m_isGameRunning) {
    statusBar()->showMessage(QStringLiteral("Ready"));
  }
}

void MainWindow::onGameContextMenu(const QPoint &pos, const GameInfo &game) {
  m_currentContextGame = game;
  QMenu *menu = createContextMenu(game);
  menu->exec(pos);
  delete menu;
}

// ============================================================================
// Context Menu
// ============================================================================

QMenu *MainWindow::createContextMenu(const GameInfo &game) {
  auto *menu = new QMenu(this);

  auto *actBoot = menu->addAction(QStringLiteral("Boot"));
  actBoot->setEnabled(!m_isGameRunning);
  connect(actBoot, &QAction::triggered, this, &MainWindow::onCtxBoot);

  auto *actBootCustom =
      menu->addAction(QStringLiteral("Boot with Custom Settings..."));
  actBootCustom->setEnabled(!m_isGameRunning);
  connect(actBootCustom, &QAction::triggered, this,
          &MainWindow::onCtxBootWithCustomSettings);

  menu->addSeparator();

  // Configure sub-menu
  auto *configSubMenu = menu->addMenu(QStringLiteral("Configure"));

  auto *actCreateConfig =
      configSubMenu->addAction(QStringLiteral("Create Custom Configuration"));
  connect(actCreateConfig, &QAction::triggered, this,
          &MainWindow::onCtxCreateCustomConfig);

  auto *actEditConfig =
      configSubMenu->addAction(QStringLiteral("Edit Custom Configuration"));
  connect(actEditConfig, &QAction::triggered, this,
          &MainWindow::onCtxEditCustomConfig);

  auto *actResetConfig =
      configSubMenu->addAction(QStringLiteral("Reset Custom Configuration"));
  connect(actResetConfig, &QAction::triggered, this,
          &MainWindow::onCtxResetCustomConfig);

  auto *actCopyConfig =
      configSubMenu->addAction(QStringLiteral("Copy Configuration"));
  connect(actCopyConfig, &QAction::triggered, this,
          &MainWindow::onCtxCopyConfiguration);

  menu->addSeparator();

  auto *actShortcut =
      menu->addAction(QStringLiteral("Create Desktop Shortcut"));
  connect(actShortcut, &QAction::triggered, this,
          &MainWindow::onCtxCreateDesktopShortcut);

  menu->addSeparator();

  auto *actOpenInstallDir =
      menu->addAction(QStringLiteral("Open Install Directory"));
  connect(actOpenInstallDir, &QAction::triggered, this,
          &MainWindow::onCtxOpenInstallDir);

  auto *actOpenSaveDir =
      menu->addAction(QStringLiteral("Open Save Data Directory"));
  connect(actOpenSaveDir, &QAction::triggered, this,
          &MainWindow::onCtxOpenSaveDataDir);

  auto *actOpenTrophyDir =
      menu->addAction(QStringLiteral("Open Trophy Directory"));
  connect(actOpenTrophyDir, &QAction::triggered, this,
          &MainWindow::onCtxOpenTrophyDir);

  auto *actOpenShaderDir =
      menu->addAction(QStringLiteral("Open Shader Cache Directory"));
  connect(actOpenShaderDir, &QAction::triggered, this,
          &MainWindow::onCtxOpenShaderCacheDir);

  menu->addSeparator();

  auto *actGameData = menu->addAction(QStringLiteral("Manage Game Data"));
  connect(actGameData, &QAction::triggered, this,
          &MainWindow::onCtxManageGameData);

  auto *actUpdates = menu->addAction(QStringLiteral("Manage Updates"));
  connect(actUpdates, &QAction::triggered, this,
          &MainWindow::onCtxManageUpdates);

  auto *actDlc = menu->addAction(QStringLiteral("Manage DLC"));
  connect(actDlc, &QAction::triggered, this, &MainWindow::onCtxManageDlc);

  menu->addSeparator();

  auto *actRemove = menu->addAction(QStringLiteral("Remove Game"));
  actRemove->setEnabled(!m_isGameRunning);
  connect(actRemove, &QAction::triggered, this, &MainWindow::onCtxRemoveGame);

  auto *actHide = menu->addAction(game.is_hidden ? QStringLiteral("Show Game")
                                                 : QStringLiteral("Hide Game"));
  connect(actHide, &QAction::triggered, this, &MainWindow::onCtxToggleHideGame);

  return menu;
}

// ============================================================================
// Context Menu Slots
// ============================================================================

void MainWindow::onCtxBoot() {
  if (!m_isGameRunning && !m_currentContextGame.install_path.isEmpty()) {
    EmulatorController::instance().bootGame(m_currentContextGame.install_path);
  }
}

void MainWindow::onCtxBootWithCustomSettings() {
  if (!m_isGameRunning && !m_currentContextGame.install_path.isEmpty()) {
    showNotImplemented(QStringLiteral("Boot with Custom Settings for %1")
                           .arg(m_currentContextGame.title));
  }
}

void MainWindow::onCtxCreateCustomConfig() {
  showNotImplemented(QStringLiteral("Create Custom Config for %1")
                         .arg(m_currentContextGame.title_id));
}

void MainWindow::onCtxEditCustomConfig() {
  showNotImplemented(QStringLiteral("Edit Custom Config for %1")
                         .arg(m_currentContextGame.title_id));
}

void MainWindow::onCtxResetCustomConfig() {
  auto result = QMessageBox::question(
      this, QStringLiteral("Reset Custom Configuration"),
      QStringLiteral(
          "Are you sure you want to reset the custom configuration for %1?")
          .arg(m_currentContextGame.title),
      QMessageBox::Yes | QMessageBox::No, QMessageBox::No);

  if (result == QMessageBox::Yes) {
    showNotImplemented(QStringLiteral("Reset Custom Config for %1")
                           .arg(m_currentContextGame.title_id));
  }
}

void MainWindow::onCtxCopyConfiguration() {
  showNotImplemented(QStringLiteral("Copy Configuration for %1")
                         .arg(m_currentContextGame.title_id));
}

void MainWindow::onCtxCreateDesktopShortcut() {
#ifdef Q_OS_WIN
  QString exePath = QCoreApplication::applicationFilePath();
  QString gamePath = m_currentContextGame.install_path;

  // Use CoCreateLink via COM on Windows
  QString lnkName =
      QStringLiteral("%1 - RPCS4.lnk").arg(m_currentContextGame.title);
  QString desktopPath =
      QStandardPaths::writableLocation(QStandardPaths::DesktopLocation);
  QString lnkPath = desktopPath + "/" + lnkName;

  // Create a batch file as a simple approach
  QString batPath =
      desktopPath + "/" +
      QStringLiteral("%1 - RPCS4.bat").arg(m_currentContextGame.title);
  QFile batFile(batPath);
  if (batFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
    QTextStream out(&batFile);
    out << "@echo off" << Qt::endl;
    out << "start \"" << exePath.replace("/", "\\") << "\" \""
        << gamePath.replace("/", "\\") << "\"" << Qt::endl;
    batFile.close();
    statusBar()->showMessage(
        QStringLiteral("Created shortcut: %1").arg(batPath), 3000);
  } else {
    QMessageBox::warning(this, QStringLiteral("Error"),
                         QStringLiteral("Failed to create desktop shortcut."));
  }
#else
  showNotImplemented("Desktop Shortcut Creation");
#endif
}

void MainWindow::onCtxOpenInstallDir() {
  if (!m_currentContextGame.install_path.isEmpty()) {
    QDesktopServices::openUrl(
        QUrl::fromLocalFile(m_currentContextGame.install_path));
  }
}

void MainWindow::onCtxOpenSaveDataDir() {
  QString saveDir = EmuSettings::instance().userDataDir() + "/savedata/" +
                    m_currentContextGame.title_id;
  if (QDir(saveDir).exists()) {
    QDesktopServices::openUrl(QUrl::fromLocalFile(saveDir));
  } else {
    QMessageBox::information(
        this, QStringLiteral("No Save Data"),
        QStringLiteral("No save data directory found for this game."));
  }
}

void MainWindow::onCtxOpenTrophyDir() {
  QString trophyDir = EmuSettings::instance().userDataDir() + "/trophy/" +
                      m_currentContextGame.title_id;
  if (QDir(trophyDir).exists()) {
    QDesktopServices::openUrl(QUrl::fromLocalFile(trophyDir));
  } else {
    QMessageBox::information(
        this, QStringLiteral("No Trophy Data"),
        QStringLiteral("No trophy data directory found for this game."));
  }
}

void MainWindow::onCtxOpenShaderCacheDir() {
  QString shaderDir = EmuSettings::instance().userDataDir() + "/shader_cache/" +
                      m_currentContextGame.title_id;
  if (QDir(shaderDir).exists()) {
    QDesktopServices::openUrl(QUrl::fromLocalFile(shaderDir));
  } else {
    QMessageBox::information(
        this, QStringLiteral("No Shader Cache"),
        QStringLiteral("No shader cache directory found for this game."));
  }
}

void MainWindow::onCtxManageGameData() {
  showNotImplemented(QStringLiteral("Game Data Management for %1")
                         .arg(m_currentContextGame.title));
}

void MainWindow::onCtxManageUpdates() {
  showNotImplemented(QStringLiteral("Update Management for %1")
                         .arg(m_currentContextGame.title));
}

void MainWindow::onCtxManageDlc() {
  showNotImplemented(
      QStringLiteral("DLC Management for %1").arg(m_currentContextGame.title));
}

void MainWindow::onCtxRemoveGame() {
  auto result = QMessageBox::question(
      this, QStringLiteral("Remove Game"),
      QStringLiteral(
          "Are you sure you want to remove \"%1\" from the game list?\n\n"
          "This will only remove the game from the list, not delete any files.")
          .arg(m_currentContextGame.title),
      QMessageBox::Yes | QMessageBox::No, QMessageBox::No);

  if (result == QMessageBox::Yes) {
    // Remove from the internal list and rescan
    for (int i = 0; i < m_allGames.size(); ++i) {
      if (m_allGames[i].title_id == m_currentContextGame.title_id) {
        m_allGames.removeAt(i);
        break;
      }
    }

    // Update views
    QList<GameInfo> visibleGames;
    for (const auto &game : m_allGames) {
      if (EmuSettings::instance().showHiddenGames() || !game.is_hidden) {
        visibleGames.append(game);
      }
    }
    m_gameListWidget->setGames(visibleGames);
    m_gameGridView->setGames(visibleGames);
    m_statusGamesLabel->setText(
        QStringLiteral("Games: %1").arg(visibleGames.size()));

    statusBar()->showMessage(
        QStringLiteral("Removed %1").arg(m_currentContextGame.title), 3000);
  }
}

void MainWindow::onCtxToggleHideGame() {
  QString titleId = m_currentContextGame.title_id;
  for (auto &game : m_allGames) {
    if (game.title_id == titleId) {
      game.is_hidden = !game.is_hidden;
      break;
    }
  }
  scanGames();
}

// ============================================================================
// Emulator Signal Slots
// ============================================================================

void MainWindow::onGameStarted(const QString &title, const QString &serial) {
  Q_UNUSED(serial)
  m_isGameRunning = true;
  updateBootStopButtonState();
  setGameListEnabled(false);
  statusBar()->showMessage(QStringLiteral("Running: %1").arg(title));
}

void MainWindow::onGameStopped() {
  m_isGameRunning = false;
  updateBootStopButtonState();
  setGameListEnabled(true);
  m_statusFpsLabel->setText(QStringLiteral("FPS: 0.0"));
  m_statusCpuLabel->setText(QStringLiteral("CPU: 0%"));
  m_statusGpuLabel->setText(QStringLiteral("GPU: 0%"));
  m_statusFrameTimeLabel->setText(QStringLiteral("Frame: 0.0 ms"));
  statusBar()->showMessage(QStringLiteral("Game stopped"), 3000);
}

void MainWindow::onGameCrashed(const QString &error) {
  m_isGameRunning = false;
  updateBootStopButtonState();
  setGameListEnabled(true);
  m_statusFpsLabel->setText(QStringLiteral("FPS: 0.0"));
  m_statusCpuLabel->setText(QStringLiteral("CPU: 0%"));
  m_statusGpuLabel->setText(QStringLiteral("GPU: 0%"));
  m_statusFrameTimeLabel->setText(QStringLiteral("Frame: 0.0 ms"));

  QMessageBox::critical(
      this, QStringLiteral("Game Crashed"),
      QStringLiteral("The game has crashed:\n\n%1").arg(error));

  statusBar()->showMessage(QStringLiteral("Game crashed"), 5000);
}

void MainWindow::onStatusUpdate(const QString &message) {
  statusBar()->showMessage(message);
}

void MainWindow::onPerformanceUpdate(double fps, double frameTime, double cpu,
                                     double gpu, double vram) {
  Q_UNUSED(vram)
  m_statusFpsLabel->setText(QStringLiteral("FPS: %1").arg(fps, 0, 'f', 1));
  m_statusCpuLabel->setText(QStringLiteral("CPU: %1%").arg(cpu, 0, 'f', 0));
  m_statusGpuLabel->setText(QStringLiteral("GPU: %1%").arg(gpu, 0, 'f', 0));
  m_statusFrameTimeLabel->setText(
      QStringLiteral("Frame: %1 ms").arg(frameTime, 0, 'f', 2));
}

// ============================================================================
// Search
// ============================================================================

void MainWindow::onSearchTextChanged(const QString &text) {
  m_gameListWidget->setFilterText(text);
  m_gameGridView->setFilterText(text);
}

// ============================================================================
// Helper
// ============================================================================

void MainWindow::showNotImplemented(const QString &feature) {
  statusBar()->showMessage(
      QStringLiteral("Not implemented yet: %1").arg(feature), 3000);
}
