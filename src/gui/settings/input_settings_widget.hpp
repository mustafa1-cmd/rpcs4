// SPDX-FileCopyrightText: 2024 RPCS4 Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QWidget>

class QComboBox;
class QGroupBox;
class QPushButton;
class QLabel;
class QStackedWidget;

class ControllerDiagramWidget;

// Forward declaration for the per-player config widgets
class PlayerInputWidget;

class InputSettingsWidget : public QWidget {
    Q_OBJECT

public:
    explicit InputSettingsWidget(QWidget* parent = nullptr);

    void loadSettings();
    void saveSettings();

private slots:
    void onPrevPlayer();
    void onNextPlayer();

private:
    void setupUi();

    QComboBox* m_handlerCombo = nullptr;
    QComboBox* m_deviceCombo = nullptr;
    QPushButton* m_configureBtn = nullptr;
    ControllerDiagramWidget* m_controllerDiagram = nullptr;
    QLabel* m_playerLabel = nullptr;
    QPushButton* m_prevPlayerBtn = nullptr;
    QPushButton* m_nextPlayerBtn = nullptr;

    int m_currentPlayer = 0;  // 0-3 for players 1-4
};

// ==========================================================================
// ControllerDiagramWidget - A custom widget that paints a DualShock layout
// ==========================================================================
class ControllerDiagramWidget : public QWidget {
    Q_OBJECT

public:
    explicit ControllerDiagramWidget(QWidget* parent = nullptr);

    QSize minimumSizeHint() const override { return QSize(280, 220); }
    QSize sizeHint() const override { return QSize(320, 240); }

protected:
    void paintEvent(QPaintEvent* event) override;
};
