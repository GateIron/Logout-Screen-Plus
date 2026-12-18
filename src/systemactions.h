// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "logoutscreenplus_export.h"

#include <QObject>

#include <QtQmlIntegration/qqmlintegration.h>
#include <functional>

class KLocalizedString;

namespace LogoutScreenPlus
{
// The screen's actions the logout greeter does not run itself.
class LOGOUTSCREENPLUS_EXPORT SystemActions : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(bool canRestartToFirmware READ canRestartToFirmware NOTIFY canRestartToFirmwareChanged)
    Q_PROPERTY(bool canUndoRestartToFirmware READ canUndoRestartToFirmware NOTIFY canUndoRestartToFirmwareChanged)
    Q_PROPERTY(bool canSwitchUser READ canSwitchUser CONSTANT)
    Q_PROPERTY(bool canChangePassword READ canChangePassword CONSTANT)
    Q_PROPERTY(bool canOpenSystemMonitor READ canOpenSystemMonitor CONSTANT)
    Q_PROPERTY(bool canOpenSettings READ canOpenSettings CONSTANT)

public:
    explicit SystemActions(QObject *parent = nullptr);

    bool canRestartToFirmware() const;
    // logind's flag is set, and undoing it would make the next restart an
    // ordinary one: not while a boot loader entry also leads to the firmware.
    bool canUndoRestartToFirmware() const;
    // A display manager that can show its login screen beside this session
    // says where, as SDDM, LightDM and Plasma Login Manager do; GDM and a
    // login on a console do not. Plasma's own canSwitchUser does not ask.
    bool canSwitchUser() const;
    bool canChangePassword() const;
    bool canOpenSystemMonitor() const;
    bool canOpenSettings() const;

    // Asks logind to start the firmware setup at the next restart; readyToRestart() or failed() follows.
    Q_INVOKABLE void restartToFirmware();
    // Asks logind for an ordinary next restart after all; restartToFirmwareUndone() or failed() follows.
    Q_INVOKABLE void undoRestartToFirmware();
    // Locks the screen, then asks the display manager for its login screen; switchedToGreeter() or failed() follows.
    Q_INVOKABLE void switchUser();
    // Opens the Users page of System Settings, where a password is changed; launched() or failed() follows.
    Q_INVOKABLE void changePassword();
    // Opens System Monitor; launched() or failed() follows.
    Q_INVOKABLE void openSystemMonitor();
    // Opens Logout Screen Plus's own page of System Settings; launched() or failed() follows.
    Q_INVOKABLE void openSettings();

Q_SIGNALS:
    void canRestartToFirmwareChanged();
    void canUndoRestartToFirmwareChanged();
    void readyToRestart();
    void restartToFirmwareUndone();
    void switchedToGreeter();
    void launched();
    // What could not be done and why, as a sentence for the screen.
    void failed(const QString &message);

private:
    void setRebootToFirmwareSetup(bool enable);
    void launch(const QString &desktopName, const KLocalizedString &cannotOpen);

    void login1Property(const QString &name, const std::function<void(const QVariant &)> &use);
    // Makes the change, then says so if whether an undo is offered changed.
    void updateFirmwareState(const std::function<void()> &change);

    bool m_canRestartToFirmware = false;
    bool m_firmwareFlag = false;
    bool m_firmwareEntry = false;
};
}
