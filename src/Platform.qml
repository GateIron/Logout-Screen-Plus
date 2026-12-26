// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick
import org.kde.coreaddons as KCoreAddons
import org.kde.plasma.private.sessions as Sessions

// What the screen needs from the machine beyond what the greeter gives it.
// The screen's tests give the screen a stand-in with the same members.
QtObject {
    id: platform

    // Where the answers come from: Plasma's session and account objects,
    // and this package's own for what Plasma does not offer.
    readonly property Sessions.SessionManagement session: Sessions.SessionManagement {}
    readonly property Sessions.SessionsModel sessions: Sessions.SessionsModel {
        includeUnusedSessions: false
        includeOwnSession: false
    }
    readonly property KCoreAddons.KUser user: KCoreAddons.KUser {}
    readonly property SystemActions system: SystemActions {
        onReadyToRestart: platform.readyToRestart()
        onRestartToFirmwareUndone: platform.restartToFirmwareUndone()
        onSwitchedToGreeter: platform.switchedToGreeter()
        onLaunched: platform.launched()
        onFailed: message => platform.failed(message)
    }
    readonly property Inhibitors inhibitors: Inhibitors {}

    readonly property bool canLock: session.canLock
    readonly property bool canSwitchUser: session.canSwitchUser && system.canSwitchUser
    readonly property int otherUsers: sessions.count
    readonly property string userName: user.fullName || user.loginName
    readonly property url userFace: user.faceIconUrl
    readonly property bool canRestartToFirmware: system.canRestartToFirmware
    readonly property bool canUndoRestartToFirmware: system.canUndoRestartToFirmware
    readonly property bool canChangePassword: system.canChangePassword
    readonly property bool canOpenSystemMonitor: system.canOpenSystemMonitor
    readonly property bool canOpenSettings: system.canOpenSettings
    // The programs holding off each, as {who, why}.
    readonly property var shutdownHolders: inhibitors.shutdown
    readonly property var sleepHolders: inhibitors.sleep

    signal readyToRestart
    signal restartToFirmwareUndone
    signal switchedToGreeter
    signal launched
    signal failed(string message)

    function restartToFirmware(): void {
        system.restartToFirmware();
    }

    function undoRestartToFirmware(): void {
        system.undoRestartToFirmware();
    }

    function switchUser(): void {
        system.switchUser();
    }

    function changePassword(): void {
        system.changePassword();
    }

    function openSystemMonitor(): void {
        system.openSystemMonitor();
    }

    function openSettings(): void {
        system.openSettings();
    }
}
