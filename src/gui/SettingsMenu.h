// SPDX-FileCopyrightText: 2026 Lordbooker
// SPDX-License-Identifier: GPL-2.0-only

#pragma once

#include <QObject>
#include <QString>

class QAction;
class QMenu;
class QWidget;
class SessionSetup;

// The Settings menu of the main window (daemon and tray icon at login, the
// look of the tray icon, LED control) and the dialog that offers the daemon
// autostart and LED control at the first start.
class SettingsMenu : public QObject {
    Q_OBJECT
public:
    // trayStyleMenu: the submenu "Tray icon" (TrayController::styleMenu()).
    SettingsMenu(QWidget *window, SessionSetup *session, QMenu *trayStyleMenu);

    QMenu *menu() const { return m_menu; }
    // "Start the daemon at login", also shown in the tray menu.
    QAction *daemonAutostartAction() const { return m_daemonAutostart; }

    // Whether "Allow LED control..." can be used (the user is not yet in the group).
    void setLedRequestable(bool requestable);
    // Tells the result of "Allow LED control...".
    void reportLedAccess(bool success, const QString &message);
    // To call when the window is shown: offers the first-run setup once.
    void windowShown() const;

private:
    void onDaemonAutostartChanged();
    void askFirstRunSetup();

    QWidget *m_window;
    SessionSetup *m_session;
    QMenu *m_menu;
    QAction *m_daemonAutostart;
    QAction *m_trayAutostart;
    QAction *m_ledAccess;
    bool m_firstRunPending;
};
