// SPDX-FileCopyrightText: 2026 Lordbooker
// SPDX-License-Identifier: GPL-2.0-only

#include "SettingsMenu.h"

#include "SessionSetup.h"

#include <QAction>
#include <QCheckBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QSettings>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

namespace {

const QString SetupDoneKey = QStringLiteral("setup/done");

}

SettingsMenu::SettingsMenu(QWidget *window, SessionSetup *session, QMenu *trayStyleMenu)
    : QObject(window), m_window(window), m_session(session), m_menu(new QMenu(tr("&Settings"), window)),
      m_firstRunPending(!QSettings().value(SetupDoneKey, false).toBool())
{
    m_daemonAutostart = m_menu->addAction(tr("Start the daemon at login"));
    m_daemonAutostart->setCheckable(true);
    m_daemonAutostart->setEnabled(false);
    connect(m_daemonAutostart, &QAction::triggered, m_session, &SessionSetup::setDaemonAutostart);
    m_trayAutostart = m_menu->addAction(tr("Show the tray icon at login"));
    m_trayAutostart->setCheckable(true);
    m_trayAutostart->setChecked(m_session->trayAutostart());
    connect(m_trayAutostart, &QAction::triggered, this, [this](bool enabled) {
        QString error;
        if (!m_session->setTrayAutostart(enabled, &error))
            QMessageBox::warning(m_window, tr("Tray icon at login"), error);
        m_trayAutostart->setChecked(m_session->trayAutostart());
    });
    m_menu->addMenu(trayStyleMenu);
    m_menu->addSeparator();
    m_ledAccess = m_menu->addAction(tr("Allow LED control..."), m_session, &SessionSetup::requestLedAccess);

    connect(m_session, &SessionSetup::daemonAutostartChanged, this, &SettingsMenu::onDaemonAutostartChanged);
}

void SettingsMenu::setLedRequestable(bool requestable)
{
    m_ledAccess->setEnabled(requestable);
}

void SettingsMenu::reportLedAccess(bool success, const QString &message)
{
    if (success) {
        QMessageBox::information(m_window, tr("LED control"),
                                 tr("Your user was added to the group \"gkey\". Log out completely and back in "
                                    "(or restart the computer) so that the change takes effect."));
    } else {
        QMessageBox::warning(m_window, tr("LED control"), message);
    }
}

void SettingsMenu::windowShown() const
{
    if (m_firstRunPending)
        QTimer::singleShot(300, this, &SettingsMenu::askFirstRunSetup);
}

void SettingsMenu::onDaemonAutostartChanged()
{
    const SessionSetup::DaemonAutostart state = m_session->daemonAutostart();
    const bool installed =
        state != SessionSetup::DaemonAutostart::NotInstalled && state != SessionSetup::DaemonAutostart::Unknown;
    m_daemonAutostart->setEnabled(installed);
    m_daemonAutostart->setChecked(state == SessionSetup::DaemonAutostart::Enabled);
    m_daemonAutostart->setToolTip(installed ? QString() : tr("The systemd user unit gkeyd.service is not installed."));
    if (m_firstRunPending && m_window->isVisible())
        QTimer::singleShot(300, this, &SettingsMenu::askFirstRunSetup);
}

// First start of the window: offer the daemon autostart and LED access in one dialog.
void SettingsMenu::askFirstRunSetup()
{
    if (!m_firstRunPending || m_session->daemonAutostart() == SessionSetup::DaemonAutostart::Unknown)
        return;
    m_firstRunPending = false;
    QSettings().setValue(SetupDoneKey, true);

    const SessionSetup::DaemonAutostart daemon = m_session->daemonAutostart();
    const bool offerDaemon =
        daemon == SessionSetup::DaemonAutostart::Disabled || daemon == SessionSetup::DaemonAutostart::Masked;
    const GroupAccess::State group = m_session->ledGroupState();
    const bool offerLed = group == GroupAccess::State::NotMember || group == GroupAccess::State::Missing;
    if (!offerDaemon && !offerLed)
        return;

    QDialog dialog(m_window);
    dialog.setWindowTitle(tr("Set up gkey-config"));
    auto *layout = new QVBoxLayout(&dialog);
    auto *intro = new QLabel(tr("Recommended for everyday use (can be changed later in the Settings menu):"), &dialog);
    intro->setWordWrap(true);
    layout->addWidget(intro);
    auto *daemonBox = new QCheckBox(tr("Start the daemon gkeyd at every login"), &dialog);
    daemonBox->setChecked(true);
    daemonBox->setVisible(offerDaemon);
    layout->addWidget(daemonBox);
    auto *ledBox =
        new QCheckBox(tr("Allow LED control (group \"gkey\"; asks for the administrator password)"), &dialog);
    ledBox->setChecked(true);
    ledBox->setVisible(offerLed);
    layout->addWidget(ledBox);
    auto *buttons = new QDialogButtonBox(&dialog);
    buttons->addButton(tr("Set up"), QDialogButtonBox::AcceptRole);
    buttons->addButton(tr("Later"), QDialogButtonBox::RejectRole);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);
    if (dialog.exec() != QDialog::Accepted)
        return;
    if (offerDaemon && daemonBox->isChecked())
        m_session->setDaemonAutostart(true);
    if (offerLed && ledBox->isChecked())
        m_session->requestLedAccess();
}
