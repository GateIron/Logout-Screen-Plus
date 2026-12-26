// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick

// Stands in for the module's Platform: a machine that offers everything,
// with nothing behind it, that records what the screen asked of it.
QtObject {
    property bool canLock: true
    property bool canSwitchUser: true
    property int otherUsers: 0
    property string userName: "Jordan Lee"
    property url userFace
    property bool canRestartToFirmware: true
    property bool canUndoRestartToFirmware: true
    property bool canChangePassword: true
    property bool canOpenSystemMonitor: true
    property bool canOpenSettings: true
    property var shutdownHolders: []
    property var sleepHolders: []

    property list<string> calls

    signal readyToRestart
    signal restartToFirmwareUndone
    signal switchedToGreeter
    signal launched
    signal failed(string message)

    function restartToFirmware(): void {
        calls.push("restartToFirmware");
    }

    function undoRestartToFirmware(): void {
        calls.push("undoRestartToFirmware");
    }

    function switchUser(): void {
        calls.push("switchUser");
    }

    function changePassword(): void {
        calls.push("changePassword");
    }

    function openSystemMonitor(): void {
        calls.push("openSystemMonitor");
    }

    function openSettings(): void {
        calls.push("openSettings");
    }
}
