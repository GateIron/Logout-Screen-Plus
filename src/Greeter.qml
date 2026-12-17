// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick

// What the screen needs from the logout greeter, however a greeter hands it
// over: what it offers, and its actions. An adapter fills it in for one kind
// of greeter; ContextGreeterScreen does for today's.
QtObject {
    // How the screen was opened: "choose" (Ctrl+Alt+Del), or the action
    // chosen in the application launcher: "logout", "restart", "shutdown".
    property string request: "choose"
    property bool mayShutDown
    property bool mayLogOut
    property bool maySleep
    property bool mayHibernate
    property bool uefi
    property bool updatePending
    // Where the next restart goes, when something has set it.
    property bool firmwareSetupNext
    property bool bootLoaderMenuNext
    property string bootLoaderEntryNext

    // The greeter's actions, which an adapter supplies. With update true,
    // the restart or shutdown installs the pending update first.
    function lock(): void {
    }
    function logOut(): void {
    }
    function sleep(): void {
    }
    function hibernate(): void {
    }
    function restart(update: bool): void {
    }
    function shutDown(update: bool): void {
    }
    function cancel(): void {
    }
}
