// SPDX-FileCopyrightText: 2024 RPCS4 Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QDialog>
#include <QStyledItemDelegate>
#include <QListView>
#include <QStackedWidget>
#include <QStringListModel>
#include <QPushButton>

// Forward declarations for settings pages
class CpuSettingsWidget;
class GpuSettingsWidget;
class AudioSettingsWidget;
class InputSettingsWidget;
class SystemSettingsWidget;
class NetworkSettingsWidget;
class AdvancedSettingsWidget;

// ==========================================================================
// SettingsSidebarDelegate - Custom item delegate for the settings sidebar
// ==========================================================================
class SettingsSidebarDelegate : public QStyledItemDelegate {
    Q_OBJECT

public:
    explicit SettingsSidebarDelegate(QObject* parent = nullptr);

    void paint(QPainter* painter, const QStyleOptionViewItem& option,
               const QModelIndex& index) const override;
    QSize sizeHint(const QStyleOptionViewItem& option,
                   const QModelIndex& index) const override;
};

// ==========================================================================
// SettingsDialog - Main configuration dialog with sidebar navigation
// ==========================================================================
class SettingsDialog : public QDialog {
    Q_OBJECT

public:
    explicit SettingsDialog(QWidget* parent = nullptr);
    ~SettingsDialog() override;

    // Open the dialog to a specific page index
    void openToPage(int index);

private slots:
    void onSidebarClicked(const QModelIndex& index);
    void onApply();
    void onOk();
    void onCancel();
    void onSettingsChanged();

protected:
    void showEvent(QShowEvent* event) override;
    void closeEvent(QCloseEvent* event) override;

private:
    void setupUi();
    void setupSidebar();
    void setupPages();
    void setupButtonBar();
    void loadAllSettings();
    void saveAllSettings();
    void connectDirtySignals(QWidget* page);

    // Sidebar
    QListView* m_sidebar = nullptr;
    QStringListModel* m_sidebarModel = nullptr;
    SettingsSidebarDelegate* m_sidebarDelegate = nullptr;

    // Content
    QStackedWidget* m_stackedWidget = nullptr;

    // Settings pages
    CpuSettingsWidget* m_cpuPage = nullptr;
    GpuSettingsWidget* m_gpuPage = nullptr;
    AudioSettingsWidget* m_audioPage = nullptr;
    InputSettingsWidget* m_inputPage = nullptr;
    SystemSettingsWidget* m_systemPage = nullptr;
    NetworkSettingsWidget* m_networkPage = nullptr;
    AdvancedSettingsWidget* m_advancedPage = nullptr;

    // Buttons
    QPushButton* m_applyBtn = nullptr;
    QPushButton* m_okBtn = nullptr;
    QPushButton* m_cancelBtn = nullptr;

    // State
    bool m_dirty = false;
};
