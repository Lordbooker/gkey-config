// SPDX-FileCopyrightText: 2026 Lordbooker
// SPDX-License-Identifier: GPL-2.0-only

#include "TrayController.h"

#include "TrayIcon.h"

#include <QAction>
#include <QActionGroup>
#include <QMenu>
#include <QSettings>
#include <QSystemTrayIcon>
#include <QWidget>

#include <utility>

namespace {

const QString StyleKey = QStringLiteral("tray/icon");

}

TrayController::TrayController(QWidget *window, const QIcon &appIcon)
    : QObject(window), m_window(window), m_appIcon(appIcon), m_styleMenu(new QMenu(tr("Tray icon"), window))
{
    // Panels that show only one-colour icons (e.g. GNOME): a matching variant.
    auto *group = new QActionGroup(this);
    const TrayIcon::Style current = TrayIcon::styleFromName(QSettings().value(StyleKey).toString());
    const std::pair<TrayIcon::Style, QString> styles[] = {
        {TrayIcon::Style::Colour, tr("In colour")},
        {TrayIcon::Style::Light, tr("One colour, light (for dark panels)")},
        {TrayIcon::Style::Dark, tr("One colour, dark (for light panels)")},
    };
    for (const auto &[style, text] : styles) {
        QAction *action = m_styleMenu->addAction(text);
        action->setCheckable(true);
        action->setChecked(style == current);
        group->addAction(action);
        connect(action, &QAction::triggered, this, [this, style] {
            QSettings().setValue(StyleKey, TrayIcon::styleName(style));
            if (m_tray)
                m_tray->setIcon(icon());
        });
    }
}

// The tray icon in the variant chosen under Settings > Tray icon.
QIcon TrayController::icon() const
{
    return TrayIcon::icon(TrayIcon::styleFromName(QSettings().value(StyleKey).toString()), m_appIcon);
}

bool TrayController::setup(QAction *daemonAutostart)
{
    if (m_tray)
        return true;
    if (!QSystemTrayIcon::isSystemTrayAvailable())
        return false;

    m_tray = new QSystemTrayIcon(icon(), this);
    m_tray->setToolTip(tr("G-Key Configuration"));
    auto *menu = new QMenu(m_window);
    menu->addAction(tr("Open configuration"), this, &TrayController::openRequested);
    menu->addSeparator();
    m_status = menu->addAction(QString());
    m_status->setEnabled(false);
    m_startStop = menu->addAction(QString(), this, &TrayController::startStopRequested);
    menu->addAction(tr("Restart daemon"), this, &TrayController::restartRequested);
    menu->addAction(daemonAutostart);
    menu->addMenu(m_styleMenu);
    menu->addSeparator();
    menu->addAction(tr("Quit tray icon"), this, &TrayController::quitRequested);
    m_tray->setContextMenu(menu);
    connect(m_tray, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger)
            emit toggleRequested();
    });
    setDaemonRunning(m_running);
    m_tray->show();
    return true;
}

void TrayController::setDaemonRunning(bool running)
{
    m_running = running;
    if (!m_tray)
        return;
    m_status->setText(running ? tr("Daemon: running") : tr("Daemon: stopped"));
    m_startStop->setText(running ? tr("Stop daemon") : tr("Start daemon"));
}

void TrayController::showClosedHint()
{
    if (!m_tray || m_hintShown)
        return;
    m_hintShown = true;
    m_tray->showMessage(tr("G-Key Configuration"),
                        tr("Still running in the system tray. The daemon keeps working without it."),
                        QSystemTrayIcon::Information, 4000);
}
