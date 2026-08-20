// SPDX-FileCopyrightText: 2024 RPCS4 Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "gui/settings/settings_dialog.hpp"
#include "gui/settings/advanced_settings_widget.hpp"
#include "gui/settings/audio_settings_widget.hpp"
#include "gui/settings/cpu_settings_widget.hpp"
#include "gui/settings/gpu_settings_widget.hpp"
#include "gui/settings/input_settings_widget.hpp"
#include "gui/settings/network_settings_widget.hpp"
#include "gui/settings/system_settings_widget.hpp"
#include "util/config.hpp"

#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPainterPath>
#include <QScrollBar>
#include <QShowEvent>
#include <QSlider>
#include <QSpinBox>
#include <QVBoxLayout>

// ==========================================================================
// SettingsSidebarDelegate
// ==========================================================================

static constexpr int kSidebarItemHeight = 42;
static constexpr int kSidebarIconWidth = 28;
static constexpr int kSidebarLeftPadding = 14;

SettingsSidebarDelegate::SettingsSidebarDelegate(QObject *parent)
    : QStyledItemDelegate(parent) {}

void SettingsSidebarDelegate::paint(QPainter *painter,
                                    const QStyleOptionViewItem &option,
                                    const QModelIndex &index) const {
  painter->save();
  painter->setRenderHint(QPainter::Antialiasing);

  const QRect rect = option.rect;
  const bool selected = option.state & QStyle::State_Selected;
  const bool hovered = option.state & QStyle::State_MouseOver;

  // Background
  if (selected) {
    // Accent highlight bar on the left + selection bg
    QPainterPath path;
    path.addRoundedRect(
        QRectF(rect.x(), rect.y(), rect.width() - 2, rect.height() - 1), 6, 6);
    painter->fillPath(path, QColor(83, 52, 131)); // #533483

    // Accent bar on the left edge
    painter->fillRect(QRect(rect.x(), rect.y() + 4, 3, rect.height() - 9),
                      QColor(233, 69, 96)); // #e94560
  } else if (hovered) {
    QPainterPath path;
    path.addRoundedRect(
        QRectF(rect.x(), rect.y(), rect.width() - 2, rect.height() - 1), 6, 6);
    painter->fillPath(path, QColor(34, 34, 74)); // #22224a
  }

  // Icon (text-based icons from the model data roles)
  QString iconText = index.data(Qt::UserRole + 1).toString();
  QString labelText = index.data(Qt::DisplayRole).toString();

  // Draw icon
  const QColor iconColor =
      selected ? QColor(233, 69, 96) : QColor(224, 224, 224);
  painter->setPen(iconColor);
  QFont iconFont = painter->font();
  iconFont.setPointSize(12);
  painter->setFont(iconFont);
  painter->drawText(QRect(rect.x() + kSidebarLeftPadding, rect.y(),
                          kSidebarIconWidth, rect.height()),
                    Qt::AlignVCenter | Qt::AlignLeft, iconText);

  // Draw label text
  const QColor textColor =
      selected ? QColor(255, 255, 255) : QColor(224, 224, 224);
  painter->setPen(textColor);
  QFont labelFont = painter->font();
  labelFont.setPointSize(10);
  if (selected) {
    labelFont.setBold(true);
  }
  painter->setFont(labelFont);
  painter->drawText(
      QRect(rect.x() + kSidebarLeftPadding + kSidebarIconWidth, rect.y(),
            rect.width() - kSidebarLeftPadding - kSidebarIconWidth - 10,
            rect.height()),
      Qt::AlignVCenter | Qt::AlignLeft, labelText);

  painter->restore();
}

QSize SettingsSidebarDelegate::sizeHint(const QStyleOptionViewItem & /*option*/,
                                        const QModelIndex & /*index*/) const {
  return QSize(160, kSidebarItemHeight);
}

// ==========================================================================
// SettingsDialog
// ==========================================================================

SettingsDialog::SettingsDialog(QWidget *parent) : QDialog(parent) {
  setupUi();
  setupSidebar();
  setupPages();
  setupButtonBar();
  setWindowTitle(tr("RPCS4 Configuration"));
  setMinimumSize(800, 550);
  resize(860, 580);

  // Style the dialog background and border
  setStyleSheet("SettingsDialog {"
                "  background-color: #1a1a2e;"
                "  border: 1px solid #2a2a4a;"
                "  border-radius: 8px;"
                "}");
}

SettingsDialog::~SettingsDialog() = default;

void SettingsDialog::setupUi() {
  auto *mainLayout = new QVBoxLayout(this);
  mainLayout->setContentsMargins(0, 0, 0, 0);
  mainLayout->setSpacing(0);

  // Header bar with title and close button (decorative)
  auto *headerBar = new QFrame();
  headerBar->setObjectName("settingsHeaderBar");
  headerBar->setFixedHeight(44);
  headerBar->setStyleSheet("QFrame#settingsHeaderBar {"
                           "  background-color: #0f3460;"
                           "  border-bottom: 1px solid #2a2a4a;"
                           "  border-top-left-radius: 8px;"
                           "  border-top-right-radius: 8px;"
                           "}");

  auto *headerLayout = new QHBoxLayout(headerBar);
  headerLayout->setContentsMargins(14, 0, 14, 0);

  auto *headerTitle = new QLabel(tr("RPCS4 Configuration"));
  headerTitle->setStyleSheet("QLabel {"
                             "  color: #e0e0e0;"
                             "  font-size: 14px;"
                             "  font-weight: bold;"
                             "  background: transparent;"
                             "}");
  headerLayout->addWidget(headerTitle);
  headerLayout->addStretch();

  mainLayout->addWidget(headerBar);

  // Content area: sidebar + stacked widget
  auto *contentLayout = new QHBoxLayout();
  contentLayout->setContentsMargins(0, 0, 0, 0);
  contentLayout->setSpacing(0);

  // Sidebar container
  auto *sidebarContainer = new QFrame();
  sidebarContainer->setObjectName("settingsSidebarContainer");
  sidebarContainer->setFixedWidth(180);
  sidebarContainer->setStyleSheet("QFrame#settingsSidebarContainer {"
                                  "  background-color: #16213e;"
                                  "  border-right: 1px solid #2a2a4a;"
                                  "}");

  auto *sidebarLayout = new QVBoxLayout(sidebarContainer);
  sidebarLayout->setContentsMargins(4, 8, 4, 8);
  sidebarLayout->setSpacing(0);

  m_sidebar = new QListView(sidebarContainer);
  m_sidebar->setObjectName("settingsSidebar");
  m_sidebar->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  m_sidebar->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
  m_sidebar->setSelectionMode(QAbstractItemView::SingleSelection);
  m_sidebar->setEditTriggers(QAbstractItemView::NoEditTriggers);
  m_sidebar->setMouseTracking(true);
  m_sidebar->setSpacing(2);
  m_sidebar->setStyleSheet("QListView#settingsSidebar {"
                           "  background: transparent;"
                           "  border: none;"
                           "  outline: none;"
                           "  show-decoration-selected: 0;"
                           "}");

  sidebarLayout->addWidget(m_sidebar);
  contentLayout->addWidget(sidebarContainer);

  // Stacked widget (right content area)
  m_stackedWidget = new QStackedWidget();
  m_stackedWidget->setObjectName("settingsStackedWidget");
  m_stackedWidget->setStyleSheet("QStackedWidget#settingsStackedWidget {"
                                 "  background-color: #1a1a2e;"
                                 "  border: none;"
                                 "}");
  contentLayout->addWidget(m_stackedWidget, 1);

  mainLayout->addLayout(contentLayout, 1);

  // Separator line before button bar
  auto *separator = new QFrame();
  separator->setFrameShape(QFrame::HLine);
  separator->setFixedHeight(1);
  separator->setStyleSheet("QFrame { background-color: #2a2a4a; }");
  mainLayout->addWidget(separator);
}

void SettingsDialog::setupSidebar() {
  // Sidebar items: display text + icon text
  // Icons stored in UserRole+1
  struct SidebarItem {
    QString label;
    QString icon;
  };

  const QList<SidebarItem> items = {
      {tr("CPU"), QStringLiteral("⚙")},
      {tr("GPU"), QStringLiteral("▶")},
      {tr("Audio"), QStringLiteral("♫")},
      {tr("Input"), QStringLiteral("🎮")},
      {tr("System"), QStringLiteral("💻")},
      {tr("Network"), QStringLiteral("🌐")},
      {tr("Advanced"), QStringLiteral("⚙")},
  };

  QStringList labels;
  QStringList icons;
  for (const auto &item : items) {
    labels << item.label;
    icons << item.icon;
  }

  m_sidebarModel = new QStringListModel(labels, this);

  // Store icon texts in the model's item data
  for (int i = 0; i < icons.size(); ++i) {
    QModelIndex idx = m_sidebarModel->index(i);
    m_sidebarModel->setData(idx, icons[i], Qt::UserRole + 1);
  }

  m_sidebar->setModel(m_sidebarModel);

  m_sidebarDelegate = new SettingsSidebarDelegate(m_sidebar);
  m_sidebar->setItemDelegate(m_sidebarDelegate);

  // Connect sidebar selection to page switching
  connect(m_sidebar->selectionModel(), &QItemSelectionModel::currentChanged,
          this, &SettingsDialog::onSidebarClicked);
}

void SettingsDialog::setupPages() {
  // Create each settings page and add to the stacked widget
  m_cpuPage = new CpuSettingsWidget(this);
  m_gpuPage = new GpuSettingsWidget(this);
  m_audioPage = new AudioSettingsWidget(this);
  m_inputPage = new InputSettingsWidget(this);
  m_systemPage = new SystemSettingsWidget(this);
  m_networkPage = new NetworkSettingsWidget(this);
  m_advancedPage = new AdvancedSettingsWidget(this);

  m_stackedWidget->addWidget(m_cpuPage);
  m_stackedWidget->addWidget(m_gpuPage);
  m_stackedWidget->addWidget(m_audioPage);
  m_stackedWidget->addWidget(m_inputPage);
  m_stackedWidget->addWidget(m_systemPage);
  m_stackedWidget->addWidget(m_networkPage);
  m_stackedWidget->addWidget(m_advancedPage);

  // Connect all child input widgets for dirty tracking
  connectDirtySignals(m_cpuPage);
  connectDirtySignals(m_gpuPage);
  connectDirtySignals(m_audioPage);
  connectDirtySignals(m_inputPage);
  connectDirtySignals(m_systemPage);
  connectDirtySignals(m_networkPage);
  connectDirtySignals(m_advancedPage);

  // Select the first item
  m_sidebar->setCurrentIndex(m_sidebarModel->index(0));
}

void SettingsDialog::setupButtonBar() {
  auto *buttonBar = new QFrame();
  buttonBar->setObjectName("settingsButtonBar");
  buttonBar->setFixedHeight(48);
  buttonBar->setStyleSheet("QFrame#settingsButtonBar {"
                           "  background-color: #16213e;"
                           "  border-bottom-left-radius: 8px;"
                           "  border-bottom-right-radius: 8px;"
                           "}");

  auto *barLayout = new QHBoxLayout(buttonBar);
  barLayout->setContentsMargins(14, 0, 14, 0);
  barLayout->addStretch();

  m_applyBtn = new QPushButton(tr("Apply"));
  m_applyBtn->setObjectName("settingsApplyBtn");
  m_applyBtn->setFixedWidth(90);
  m_applyBtn->setEnabled(false);
  m_applyBtn->setToolTip(tr("Save settings and keep this dialog open"));

  m_okBtn = new QPushButton(tr("OK"));
  m_okBtn->setObjectName("settingsOkBtn");
  m_okBtn->setFixedWidth(90);
  m_okBtn->setDefault(true);
  m_okBtn->setToolTip(tr("Save settings and close this dialog"));

  m_cancelBtn = new QPushButton(tr("Cancel"));
  m_cancelBtn->setObjectName("settingsCancelBtn");
  m_cancelBtn->setFixedWidth(90);
  m_cancelBtn->setToolTip(tr("Discard changes and close this dialog"));

  barLayout->addWidget(m_applyBtn);
  barLayout->addWidget(m_okBtn);
  barLayout->addWidget(m_cancelBtn);

  layout()->addWidget(buttonBar);

  connect(m_applyBtn, &QPushButton::clicked, this, &SettingsDialog::onApply);
  connect(m_okBtn, &QPushButton::clicked, this, &SettingsDialog::onOk);
  connect(m_cancelBtn, &QPushButton::clicked, this, &SettingsDialog::onCancel);
}

void SettingsDialog::onSidebarClicked(const QModelIndex &index) {
  if (index.isValid()) {
    m_stackedWidget->setCurrentIndex(index.row());
  }
}

void SettingsDialog::onApply() {
  saveAllSettings();
  EmuSettings::instance().save();
  m_dirty = false;
  m_applyBtn->setEnabled(false);
}

void SettingsDialog::onOk() {
  saveAllSettings();
  EmuSettings::instance().save();
  m_dirty = false;
  accept();
}

void SettingsDialog::onCancel() {
  m_dirty = false;
  reject();
}

void SettingsDialog::onSettingsChanged() {
  if (!m_dirty) {
    m_dirty = true;
    m_applyBtn->setEnabled(true);
  }
}

void SettingsDialog::connectDirtySignals(QWidget *page) {
  // Recursively find all input widgets and connect their change signals
  const auto children = page->findChildren<QComboBox *>();
  for (auto *combo : children) {
    connect(combo, &QComboBox::currentIndexChanged, this,
            &SettingsDialog::onSettingsChanged);
  }

  const auto checkboxes = page->findChildren<QCheckBox *>();
  for (auto *check : checkboxes) {
    connect(check, &QCheckBox::stateChanged, this,
            &SettingsDialog::onSettingsChanged);
  }

  const auto spinboxes = page->findChildren<QSpinBox *>();
  for (auto *spin : spinboxes) {
    connect(spin, &QSpinBox::valueChanged, this,
            &SettingsDialog::onSettingsChanged);
  }

  const auto lineedits = page->findChildren<QLineEdit *>();
  for (auto *edit : lineedits) {
    connect(edit, &QLineEdit::textChanged, this,
            &SettingsDialog::onSettingsChanged);
  }

  const auto sliders = page->findChildren<QSlider *>();
  for (auto *slider : sliders) {
    connect(slider, &QSlider::valueChanged, this,
            &SettingsDialog::onSettingsChanged);
  }
}

void SettingsDialog::showEvent(QShowEvent *event) {
  QDialog::showEvent(event);

  // Block signals on all input widgets to prevent false dirty state
  // while we load the current settings into the UI.
  const auto allCombos = findChildren<QComboBox *>();
  const auto allChecks = findChildren<QCheckBox *>();
  const auto allSpins = findChildren<QSpinBox *>();
  const auto allEdits = findChildren<QLineEdit *>();
  const auto allSliders = findChildren<QSlider *>();

  for (auto *w : allCombos)
    w->blockSignals(true);
  for (auto *w : allChecks)
    w->blockSignals(true);
  for (auto *w : allSpins)
    w->blockSignals(true);
  for (auto *w : allEdits)
    w->blockSignals(true);
  for (auto *w : allSliders)
    w->blockSignals(true);

  loadAllSettings();

  for (auto *w : allCombos)
    w->blockSignals(false);
  for (auto *w : allChecks)
    w->blockSignals(false);
  for (auto *w : allSpins)
    w->blockSignals(false);
  for (auto *w : allEdits)
    w->blockSignals(false);
  for (auto *w : allSliders)
    w->blockSignals(false);

  m_dirty = false;
  m_applyBtn->setEnabled(false);
}

void SettingsDialog::closeEvent(QCloseEvent *event) {
  if (m_dirty) {
    // Ask user if they want to save before closing
    // For simplicity, we just discard on close
    m_dirty = false;
  }
  QDialog::closeEvent(event);
}

void SettingsDialog::loadAllSettings() {
  m_cpuPage->loadSettings();
  m_gpuPage->loadSettings();
  m_audioPage->loadSettings();
  m_inputPage->loadSettings();
  m_systemPage->loadSettings();
  m_networkPage->loadSettings();
  m_advancedPage->loadSettings();
}

void SettingsDialog::saveAllSettings() {
  m_cpuPage->saveSettings();
  m_gpuPage->saveSettings();
  m_audioPage->saveSettings();
  m_inputPage->saveSettings();
  m_systemPage->saveSettings();
  m_networkPage->saveSettings();
  m_advancedPage->saveSettings();
}

void SettingsDialog::openToPage(int index) {
  if (index >= 0 && index < m_stackedWidget->count()) {
    m_sidebar->setCurrentIndex(m_sidebarModel->index(index));
    m_stackedWidget->setCurrentIndex(index);
  }
}
