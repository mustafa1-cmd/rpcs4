// SPDX-FileCopyrightText: 2024 RPCS4 Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "gui/settings/input_settings_widget.hpp"
#include "util/config.hpp"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QComboBox>
#include <QPushButton>
#include <QLabel>
#include <QDialog>
#include <QDialogButtonBox>
#include <QPainter>
#include <QPainterPath>
#include <QFontMetrics>

// ==========================================================================
// ControllerDiagramWidget
// ==========================================================================

ControllerDiagramWidget::ControllerDiagramWidget(QWidget* parent)
    : QWidget(parent) {
    setMinimumSize(280, 220);
}

void ControllerDiagramWidget::paintEvent(QPaintEvent* /*event*/) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const int w = width();
    const int h = height();

    // Controller body outline
    const QColor borderColor(42, 42, 74);  // #2a2a4a
    const QColor bodyColor(22, 33, 62);     // #16213e
    const QColor textColor(224, 224, 224);  // #e0e0e0
    const QColor buttonColor(83, 52, 131);  // #533483
    const QColor accentColor(233, 69, 96);  // #e94560
    const QColor stickColor(42, 42, 74);    // #2a2a4a

    const QFont btnFont(font().family(), 8, QFont::Bold);
    const QFont labelFont(font().family(), 7);

    // Draw controller body
    QPainterPath bodyPath;
    const qreal cx = w / 2.0;
    const qreal cy = h / 2.0;
    const qreal bodyW = w * 0.82;
    const qreal bodyH = h * 0.75;

    bodyPath.addRoundedRect(
        QRectF(cx - bodyW / 2, cy - bodyH / 2, bodyW, bodyH), 20, 20);
    painter.setPen(QPen(borderColor, 2));
    painter.setBrush(bodyColor);
    painter.drawPath(bodyPath);

    // Helper to draw a button
    auto drawButton = [&](const QString& text, qreal x, qreal y, qreal radius = 14) {
        painter.setPen(QPen(borderColor, 1.5));
        painter.setBrush(buttonColor);
        painter.drawEllipse(QPointF(x, y), radius, radius);
        painter.setPen(textColor);
        painter.setFont(btnFont);
        painter.drawText(QRectF(x - radius, y - radius, radius * 2, radius * 2),
                          Qt::AlignCenter, text);
    };

    // Helper to draw a shoulder button (rounded rect)
    auto drawShoulder = [&](const QString& text, qreal x, qreal y, qreal bw, qreal bh) {
        painter.setPen(QPen(borderColor, 1.5));
        painter.setBrush(buttonColor);
        painter.drawRoundedRect(QRectF(x, y, bw, bh), 6, 6);
        painter.setPen(textColor);
        painter.setFont(btnFont);
        painter.drawText(QRectF(x, y, bw, bh), Qt::AlignCenter, text);
    };

    // Helper to draw a stick
    auto drawStick = [&](const QString& label, qreal x, qreal y) {
        painter.setPen(QPen(borderColor, 1.5));
        painter.setBrush(stickColor);
        painter.drawEllipse(QPointF(x, y), 18, 18);
        painter.setPen(textColor);
        painter.setFont(labelFont);
        painter.drawText(QRectF(x - 30, y + 20, 60, 16), Qt::AlignCenter, label);
    };

    // L1 / R1
    const qreal shoulderY = cy - bodyH / 2 + 10;
    drawShoulder(QStringLiteral("L1"), cx - bodyW / 2 + 15, shoulderY, 50, 18);
    drawShoulder(QStringLiteral("R1"), cx + bodyW / 2 - 65, shoulderY, 50, 18);

    // L2 / R2
    drawShoulder(QStringLiteral("L2"), cx - bodyW / 2 + 15, shoulderY + 22, 50, 18);
    drawShoulder(QStringLiteral("R2"), cx + bodyW / 2 - 65, shoulderY + 22, 50, 18);

    // Face buttons (right side)
    const qreal faceX = cx + bodyW / 4 - 5;
    const qreal faceCY = cy - 5;
    const qreal faceSpacing = 30;

    drawButton(QStringLiteral("△"), faceX, faceCY - faceSpacing, 13);
    drawButton(QStringLiteral("□"), faceX - faceSpacing, faceCY, 13);
    drawButton(QStringLiteral("✕"), faceX + faceSpacing, faceCY, 13, 13);
    drawButton(QStringLiteral("○"), faceX, faceCY + faceSpacing, 13);

    // D-Pad (left side) - simplified as a cross
    const qreal dpadX = cx - bodyW / 4 + 5;
    const qreal dpadCY = cy - 5;
    const qreal dpadArm = 14;
    const qreal dpadW = 10;

    painter.setPen(QPen(borderColor, 1.5));
    painter.setBrush(buttonColor);
    // Vertical arm
    painter.drawRoundedRect(QRectF(dpadX - dpadW / 2, dpadCY - dpadArm, dpadW, dpadArm * 2), 2, 2);
    // Horizontal arm
    painter.drawRoundedRect(QRectF(dpadX - dpadArm, dpadCY - dpadW / 2, dpadArm * 2, dpadW), 2, 2);

    // Touch Pad
    const qreal touchY = cy + 20;
    const qreal touchW = bodyW * 0.38;
    const qreal touchH = 30;
    painter.setPen(QPen(borderColor, 1.5));
    painter.setBrush(QColor(30, 30, 60));
    painter.drawRoundedRect(QRectF(cx - touchW / 2, touchY, touchW, touchH), 6, 6);
    painter.setPen(textColor);
    painter.setFont(labelFont);
    painter.drawText(QRectF(cx - touchW / 2, touchY, touchW, touchH),
                      Qt::AlignCenter, tr("Touch Pad"));

    // L3 / R3 buttons below sticks
    const qreal stickY = cy + 5;
    const qreal stickSpacing = bodyW * 0.3;

    // Left stick
    drawStick(tr("Left Stick"), cx - stickSpacing / 2, stickY);
    // Right stick
    drawStick(tr("Right Stick"), cx + stickSpacing / 2, stickY);

    // L3 / R3 labels inside sticks
    painter.setFont(QFont(font().family(), 6, QFont::Bold));
    painter.setPen(accentColor);
    painter.drawText(QRectF(cx - stickSpacing / 2 - 12, stickY - 8, 24, 16),
                      Qt::AlignCenter, QStringLiteral("L3"));
    painter.drawText(QRectF(cx + stickSpacing / 2 - 12, stickY - 8, 24, 16),
                      Qt::AlignCenter, QStringLiteral("R3"));
}

// ==========================================================================
// InputSettingsWidget
// ==========================================================================

InputSettingsWidget::InputSettingsWidget(QWidget* parent)
    : QWidget(parent) {
    setupUi();
}

void InputSettingsWidget::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(12);

    // Page title
    auto* titleLabel = new QLabel(tr("Input / Controllers"));
    titleLabel->setObjectName("settingsPageTitle");
    titleLabel->setStyleSheet(
        "QLabel#settingsPageTitle {"
        "  font-size: 18px;"
        "  font-weight: bold;"
        "  color: #e94560;"
        "  padding-bottom: 6px;"
        "}");
    mainLayout->addWidget(titleLabel);

    // --- Player 1 (current player) Group ---
    auto* playerGroup = new QGroupBox(tr("Player %1").arg(m_currentPlayer + 1));
    playerGroup->setObjectName("inputPlayerGroup");
    auto* playerForm = new QFormLayout(playerGroup);
    playerForm->setContentsMargins(10, 18, 10, 10);
    playerForm->setSpacing(10);
    playerForm->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);

    // Handler
    m_handlerCombo = new QComboBox();
    m_handlerCombo->setObjectName("handlerCombo");
    m_handlerCombo->addItem(tr("DualSense"), QStringLiteral("DualSense"));
    m_handlerCombo->addItem(tr("DualShock 4"), QStringLiteral("DualShock4"));
    m_handlerCombo->addItem(tr("XInput"), QStringLiteral("XInput"));
    m_handlerCombo->addItem(tr("Keyboard"), QStringLiteral("Keyboard"));
    m_handlerCombo->addItem(tr("Generic HID"), QStringLiteral("GenericHID"));
    m_handlerCombo->setToolTip(
        tr("Select the input handler for this controller slot.
"
           "DualSense: PlayStation 5 DualSense controller.
"
           "DualShock 4: PlayStation 4 DualShock 4 controller.
"
           "XInput: Xbox controller.
"
           "Keyboard: Use keyboard as controller.
"
           "Generic HID: Generic controller support."));
    playerForm->addRow(tr("Handler:"), m_handlerCombo);

    // Device
    m_deviceCombo = new QComboBox();
    m_deviceCombo->setObjectName("deviceCombo");
    m_deviceCombo->addItem(tr("Not Connected"), QStringLiteral("none"));
    m_deviceCombo->setToolTip(
        tr("Select the connected input device.
"
           "Devices are populated from the input backend (SDL2)."));
    playerForm->addRow(tr("Device:"), m_deviceCombo);

    // Configure Button
    m_configureBtn = new QPushButton(tr("Configure Controller..."));
    m_configureBtn->setObjectName("configureControllerBtn");
    m_configureBtn->setToolTip(
        tr("Open the controller configuration dialog to map buttons and axes."));
    connect(m_configureBtn, &QPushButton::clicked, this, [this]() {
        QDialog configDlg(this);
        configDlg.setWindowTitle(tr("Configure Controller - Player %1").arg(m_currentPlayer + 1));
        configDlg.setMinimumSize(400, 300);

        auto* layout = new QVBoxLayout(&configDlg);
        auto* infoLabel = new QLabel(
            tr("Controller configuration for Player %1 is not yet implemented.\n\n"
               "This dialog will allow button mapping, axis calibration, "
               "and sensitivity adjustment in a future update.").arg(m_currentPlayer + 1));
        infoLabel->setWordWrap(true);
        infoLabel->setAlignment(Qt::AlignCenter);
        layout->addWidget(infoLabel, 1);

        auto* btnBox = new QDialogButtonBox(QDialogButtonBox::Ok);
        connect(btnBox, &QDialogButtonBox::accepted, &configDlg, &QDialog::accept);
        layout->addWidget(btnBox);

        configDlg.exec();
    });
    playerForm->addRow(m_configureBtn);

    mainLayout->addWidget(playerGroup);

    // --- Controller Layout Group ---
    auto* layoutGroup = new QGroupBox(tr("Controller Layout"));
    layoutGroup->setObjectName("controllerLayoutGroup");
    auto* layoutVBox = new QVBoxLayout(layoutGroup);
    layoutVBox->setContentsMargins(10, 18, 10, 10);
    layoutVBox->setSpacing(8);

    m_controllerDiagram = new ControllerDiagramWidget();
    m_controllerDiagram->setObjectName("controllerDiagram");
    layoutVBox->addWidget(m_controllerDiagram, 1, Qt::AlignCenter);

    mainLayout->addWidget(layoutGroup);

    // --- Player Navigation ---
    auto* navLayout = new QHBoxLayout();
    navLayout->setSpacing(8);

    m_playerLabel = new QLabel(tr("Player %1").arg(m_currentPlayer + 1));
    m_playerLabel->setObjectName("playerLabel");
    m_playerLabel->setAlignment(Qt::AlignCenter);
    m_playerLabel->setStyleSheet(
        "QLabel#playerLabel { font-weight: bold; font-size: 13px; }");

    m_prevPlayerBtn = new QPushButton(tr("←"));
    m_prevPlayerBtn->setObjectName("prevPlayerBtn");
    m_prevPlayerBtn->setFixedWidth(40);
    m_prevPlayerBtn->setToolTip(tr("Previous player"));
    connect(m_prevPlayerBtn, &QPushButton::clicked, this, &InputSettingsWidget::onPrevPlayer);

    m_nextPlayerBtn = new QPushButton(tr("→"));
    m_nextPlayerBtn->setObjectName("nextPlayerBtn");
    m_nextPlayerBtn->setFixedWidth(40);
    m_nextPlayerBtn->setToolTip(tr("Next player"));
    connect(m_nextPlayerBtn, &QPushButton::clicked, this, &InputSettingsWidget::onNextPlayer);

    navLayout->addStretch();
    navLayout->addWidget(m_prevPlayerBtn);
    navLayout->addWidget(m_playerLabel);
    navLayout->addWidget(m_nextPlayerBtn);
    navLayout->addStretch();

    mainLayout->addLayout(navLayout);
    mainLayout->addStretch();
}

void InputSettingsWidget::onPrevPlayer() {
    if (m_currentPlayer > 0) {
        --m_currentPlayer;
        m_playerLabel->setText(tr("Player %1").arg(m_currentPlayer + 1));
        // Update group box title
        auto* playerGroup = findChild<QGroupBox*>("inputPlayerGroup");
        if (playerGroup) {
            playerGroup->setTitle(tr("Player %1").arg(m_currentPlayer + 1));
        }
    }
}

void InputSettingsWidget::onNextPlayer() {
    if (m_currentPlayer < 3) {
        ++m_currentPlayer;
        m_playerLabel->setText(tr("Player %1").arg(m_currentPlayer + 1));
        // Update group box title
        auto* playerGroup = findChild<QGroupBox*>("inputPlayerGroup");
        if (playerGroup) {
            playerGroup->setTitle(tr("Player %1").arg(m_currentPlayer + 1));
        }
    }
}

void InputSettingsWidget::loadSettings() {
    // Input settings are not currently persisted in EmuSettings.
    // Load defaults.
    m_handlerCombo->setCurrentIndex(1);  // DualShock 4
    m_deviceCombo->setCurrentIndex(0);   // Not Connected
}

void InputSettingsWidget::saveSettings() {
    // Input settings are not currently persisted in EmuSettings.
    // No-op for now; input configuration will be saved separately.
}
