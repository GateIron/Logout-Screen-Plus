// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#include "systemactions.h"

#include <KAuthorized>
#include <KIO/ApplicationLauncherJob>
#include <KLocalizedString>
#include <KService>
#include <KShell>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusVariant>
#include <QStandardPaths>

using namespace Qt::StringLiterals;

namespace LogoutScreenPlus
{
static const QString changePasswordService = u"kcm_users"_s;
static const QString systemMonitorService = u"org.kde.plasma-systemmonitor"_s;
static const QString settingsService = u"kcm_logoutscreenplus"_s;

static const QString login1Service = u"org.freedesktop.login1"_s;
static const QString login1Path = u"/org/freedesktop/login1"_s;
static const QString login1Interface = u"org.freedesktop.login1.Manager"_s;

static QDBusMessage login1Call(const QString &method)
{
    return QDBusMessage::createMethodCall(login1Service, login1Path, login1Interface, method);
}

// The desktop entry is there and so is the program it runs: kcm_users.desktop comes with plasma-workspace, the
// System Settings it starts in a package of its own.
static bool installed(const QString &desktopName)
{
    const KService::Ptr service = KService::serviceByDesktopName(desktopName);
    return service && !QStandardPaths::findExecutable(KShell::splitArgs(service->exec()).value(0)).isEmpty();
}

SystemActions::SystemActions(QObject *parent)
    : QObject(parent)
{
    // Asynchronous: the greeter shows the screen without waiting on the system bus.
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(login1Call(u"CanRebootToFirmwareSetup"_s)), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *watcher) {
        watcher->deleteLater();
        const QDBusPendingReply<QString> reply = *watcher;
        // Not "challenge": a polkit prompt takes the focus, the greeter quits when it loses it, and the flag
        // may be set anyway. logind's own policy says "yes" to an active local session.
        const bool can = reply.isValid() && reply.value() == u"yes";
        if (m_canRestartToFirmware != can) {
            updateFirmwareState([this, can] {
                m_canRestartToFirmware = can;
            });
            Q_EMIT canRestartToFirmwareChanged();
        }
    });
    // The greeter's own "the computer will enter the firmware settings" is
    // either of these; only the first is ours to undo.
    login1Property(u"RebootToFirmwareSetup"_s, [this](const QVariant &value) {
        m_firmwareFlag = value.toBool();
    });
    login1Property(u"RebootToBootLoaderEntry"_s, [this](const QVariant &value) {
        m_firmwareEntry = value.toString().contains(u"reboot-to-firmware-setup");
    });
}

void SystemActions::login1Property(const QString &name, const std::function<void(const QVariant &)> &use)
{
    QDBusMessage message = QDBusMessage::createMethodCall(login1Service, login1Path, u"org.freedesktop.DBus.Properties"_s, u"Get"_s);
    message.setArguments({login1Interface, name});
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(message), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, use](QDBusPendingCallWatcher *watcher) {
        watcher->deleteLater();
        const QDBusPendingReply<QDBusVariant> reply = *watcher;
        if (!reply.isValid()) {
            return;
        }
        updateFirmwareState([&use, &reply] {
            use(reply.value().variant());
        });
    });
}

void SystemActions::updateFirmwareState(const std::function<void()> &change)
{
    const bool couldUndo = canUndoRestartToFirmware();
    change();
    if (canUndoRestartToFirmware() != couldUndo) {
        Q_EMIT canUndoRestartToFirmwareChanged();
    }
}

bool SystemActions::canRestartToFirmware() const
{
    return m_canRestartToFirmware;
}

bool SystemActions::canUndoRestartToFirmware() const
{
    return m_canRestartToFirmware && m_firmwareFlag && !m_firmwareEntry;
}

bool SystemActions::canSwitchUser() const
{
    return !qEnvironmentVariableIsEmpty("XDG_SEAT_PATH");
}

bool SystemActions::canChangePassword() const
{
    return installed(changePasswordService);
}

bool SystemActions::canOpenSystemMonitor() const
{
    return installed(systemMonitorService);
}

// Not where an administrator has restricted the page: the gear would close the screen for nothing.
bool SystemActions::canOpenSettings() const
{
    return installed(settingsService) && KAuthorized::authorizeControlModule(settingsService);
}

void SystemActions::restartToFirmware()
{
    setRebootToFirmwareSetup(true);
}

// When a restart to the firmware is cancelled on its way (an app with unsaved
// work, and its Cancel), logind keeps the flag, and the next restart from
// anywhere would open the firmware setup.
void SystemActions::undoRestartToFirmware()
{
    setRebootToFirmwareSetup(false);
}

void SystemActions::setRebootToFirmwareSetup(bool enable)
{
    QDBusMessage message = login1Call(u"SetRebootToFirmwareSetup"_s);
    message.setArguments({enable});
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(message), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, enable](QDBusPendingCallWatcher *watcher) {
        watcher->deleteLater();
        const QDBusPendingReply<> reply = *watcher;
        if (reply.isError()) {
            Q_EMIT failed(enable ? i18n("Could not restart to the firmware settings: %1", reply.error().message())
                                 : i18n("Could not undo the restart into the firmware settings: %1", reply.error().message()));
            return;
        }
        updateFirmwareState([this, enable] {
            m_firmwareFlag = enable;
        });
        if (enable) {
            Q_EMIT readyToRestart();
        } else {
            Q_EMIT restartToFirmwareUndone();
        }
    });
}

// The two calls Plasma's SessionManagement::switchUser() makes, in its order,
// made here because it reports nothing of how they went. The greeter could
// then only close at once, and the request for the login screen, sent once
// the lock has answered, would go with its process. Here it stays until both
// have answered, and a refusal is shown.
void SystemActions::switchUser()
{
    const QString seat = qEnvironmentVariable("XDG_SEAT_PATH");
    if (seat.isEmpty()) {
        Q_EMIT failed(i18n("Could not switch user: the display manager does not offer it"));
        return;
    }
    // The lock asked for first, as Plasma does: the session must not be left
    // open behind the login screen, to anyone who switches back to it. The
    // screen locker answers once asked, not once locked.
    const QDBusMessage lock = QDBusMessage::createMethodCall(u"org.freedesktop.ScreenSaver"_s, u"/ScreenSaver"_s, u"org.freedesktop.ScreenSaver"_s, u"Lock"_s);
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(lock), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, seat](QDBusPendingCallWatcher *watcher) {
        watcher->deleteLater();
        if (watcher->isError()) {
            Q_EMIT failed(i18n("Could not switch user: %1", watcher->error().message()));
            return;
        }
        const QDBusMessage toGreeter =
            QDBusMessage::createMethodCall(u"org.freedesktop.DisplayManager"_s, seat, u"org.freedesktop.DisplayManager.Seat"_s, u"SwitchToGreeter"_s);
        auto *switching = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(toGreeter), this);
        connect(switching, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *switching) {
            switching->deleteLater();
            if (switching->isError()) {
                Q_EMIT failed(i18n("Could not switch user: %1", switching->error().message()));
            } else {
                Q_EMIT switchedToGreeter();
            }
        });
    });
}

// Each with its own sentence, which a translator can shape around the reason.
void SystemActions::changePassword()
{
    launch(changePasswordService, ki18nc("%1 is why", "Could not open the Users page of System Settings: %1"));
}

void SystemActions::openSystemMonitor()
{
    launch(systemMonitorService, ki18nc("%1 is why", "Could not open System Monitor: %1"));
}

void SystemActions::openSettings()
{
    launch(settingsService, ki18nc("%1 is why", "Could not open the settings of Logout Screen Plus: %1"));
}

void SystemActions::launch(const QString &desktopName, const KLocalizedString &cannotOpen)
{
    const KService::Ptr service = KService::serviceByDesktopName(desktopName);
    if (!service) {
        Q_EMIT failed(cannotOpen.subs(i18nc("why a program could not be opened", "it is not installed")).toString());
        return;
    }
    // The launcher set this so the greeter would load this package, which it
    // has by now. An app inherits the greeter's environment, and a plasmashell
    // started from it would take this package for the desktop's shell.
    qunsetenv("PLASMA_DEFAULT_SHELL");
    auto *job = new KIO::ApplicationLauncherJob(service);
    connect(job, &KJob::result, this, [this, job, cannotOpen] {
        if (job->error()) {
            Q_EMIT failed(cannotOpen.subs(job->errorString()).toString());
        } else {
            Q_EMIT launched();
        }
    });
    job->start();
}
}
