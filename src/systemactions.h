// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "logoutscreenplus_export.h"

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

namespace LogoutScreenPlus
{
/// The screen's actions the logout greeter does not run itself.
class LOGOUTSCREENPLUS_EXPORT SystemActions : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(bool canRestartToFirmware READ canRestartToFirmware NOTIFY canRestartToFirmwareChanged)
    Q_PROPERTY(bool canChangePassword READ canChangePassword CONSTANT)
    Q_PROPERTY(bool canOpenSystemMonitor READ canOpenSystemMonitor CONSTANT)
    Q_PROPERTY(bool canOpenSettings READ canOpenSettings CONSTANT)

public:
    explicit SystemActions(QObject *parent = nullptr);

    bool canRestartToFirmware() const;
    bool canChangePassword() const;
    bool canOpenSystemMonitor() const;
    bool canOpenSettings() const;

    /// Asks logind to start the firmware setup at the next restart; readyToRestart() or failed() follows.
    Q_INVOKABLE void restartToFirmware();
    /// Opens the Users page of System Settings, where a password is changed; launched() or failed() follows.
    Q_INVOKABLE void changePassword();
    /// Opens System Monitor; launched() or failed() follows.
    Q_INVOKABLE void openSystemMonitor();
    /// Opens Logout Screen Plus's own page of System Settings; launched() or failed() follows.
    Q_INVOKABLE void openSettings();

Q_SIGNALS:
    void canRestartToFirmwareChanged();
    void readyToRestart();
    void launched();
    void failed(const QString &message);

private:
    void launch(const QString &desktopName);

    bool m_canRestartToFirmware = false;
};
}
