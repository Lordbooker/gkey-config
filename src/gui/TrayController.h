// SPDX-FileCopyrightText: 2026 Lordbooker
// SPDX-License-Identifier: GPL-2.0-only

#pragma once

#include <QIcon>
#include <QObject>

class QAction;
class QMenu;
class QSystemTrayIcon;
class QWidget;

// The tray icon of the configuration tool: its menu, the choice of its look
// (Settings > Tray icon, TrayIcon::Style) and the hint shown when the window
// is closed. What its menu entries do is up to the window (signals).
class TrayController : public QObject {
    Q_OBJECT
public:
    // appIcon: the icon in colour (TrayIcon::Style::Colour).
    TrayController(QWidget *window, const QIcon &appIcon);

    // Submenu "Tray icon" (in colour or one colour); also in the tray menu.
    QMenu *styleMenu() const { return m_styleMenu; }

    // Creates the tray icon when a system tray is available; returns true if
    // it exists. daemonAutostart: the action of the Settings menu, shown in the
    // tray menu as well.
    bool setup(QAction *daemonAutostart);
    bool exists() const { return m_tray != nullptr; }

    // Texts of the daemon entries.
    void setDaemonRunning(bool running);

    // Once per run: tells that the tool keeps running in the tray when the
    // window was closed.
    void showClosedHint();

signals:
    void openRequested();
    // The icon was clicked: show or hide the window.
    void toggleRequested();
    // Stop the daemon when it runs, else start it.
    void startStopRequested();
    void restartRequested();
    void quitRequested();

private:
    QIcon icon() const;

    QWidget *m_window;
    QIcon m_appIcon;
    QMenu *m_styleMenu;
    QSystemTrayIcon *m_tray = nullptr;
    QAction *m_status = nullptr;
    QAction *m_startStop = nullptr;
    bool m_running = false;
    bool m_hintShown = false;
};
