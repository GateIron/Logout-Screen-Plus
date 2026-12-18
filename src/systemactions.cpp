// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#include "systemactions.h"

#include <KAuthorized>
#include <KIO/ApplicationLauncherJob>
#include <KService>
#include <KShell>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QStandardPaths>

using namespace Qt::StringLiterals;

namespace LogoutScreenPlus
{
static const QString changePasswordService = u"kcm_users"_s;
static const QString systemMonitorService = u"org.kde.plasma-systemmonitor"_s;
static const QString settingsService = u"kcm_logoutscreenplus"_s;

static QDBusMessage login1Call(const QString &method)
{
    return QDBusMessage::createMethodCall(u"org.freedesktop.login1"_s, u"/org/freedesktop/login1"_s, u"org.freedesktop.login1.Manager"_s, method);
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
            m_canRestartToFirmware = can;
            Q_EMIT canRestartToFirmwareChanged();
        }
    });
}

bool SystemActions::canRestartToFirmware() const
{
    return m_canRestartToFirmware;
}

// The desktop entry is there and so is the program it runs: kcm_users.desktop comes with plasma-workspace, the
// System Settings it starts in a package of its own.
static bool installed(const QString &desktopName)
{
    const KService::Ptr service = KService::serviceByDesktopName(desktopName);
    return service && !QStandardPaths::findExecutable(KShell::splitArgs(service->exec()).value(0)).isEmpty();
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
    QDBusMessage message = login1Call(u"SetRebootToFirmwareSetup"_s);
    message.setArguments({true});
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(message), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *watcher) {
        watcher->deleteLater();
        const QDBusPendingReply<> reply = *watcher;
        if (reply.isError()) {
            Q_EMIT failed(reply.error().message());
        } else {
            Q_EMIT readyToRestart();
        }
    });
}

void SystemActions::changePassword()
{
    launch(changePasswordService);
}

void SystemActions::openSystemMonitor()
{
    launch(systemMonitorService);
}

void SystemActions::openSettings()
{
    launch(settingsService);
}

void SystemActions::launch(const QString &desktopName)
{
    const KService::Ptr service = KService::serviceByDesktopName(desktopName);
    if (!service) {
        Q_EMIT failed(u"%1 is not installed"_s.arg(desktopName));
        return;
    }
    // The launcher set this so the greeter would load this package, which it
    // has by now. An app inherits the greeter's environment, and a plasmashell
    // started from it would take this package for the desktop's shell.
    qunsetenv("PLASMA_DEFAULT_SHELL");
    auto *job = new KIO::ApplicationLauncherJob(service);
    connect(job, &KJob::result, this, [this, job] {
        if (job->error()) {
            Q_EMIT failed(job->errorString());
        } else {
            Q_EMIT launched();
        }
    });
    job->start();
}
}
