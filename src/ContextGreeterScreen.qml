// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick

// The adapter for Plasma 6.8's logout greeter, which hands the screen
// context properties and connects the signals below on the screen's root.
// The only file that names them, as check/greeterinterface.h lists them;
// the compatibility check fails a greeter that lacks any.
LogoutScreen {
    id: root

    signal logoutRequested
    signal haltRequested
    signal haltUpdateRequested
    signal suspendRequested(int spdMethod)
    signal rebootRequested
    signal rebootRequested2(int opt)
    signal rebootUpdateRequested
    signal cancelRequested
    signal lockScreenRequested
    signal cancelSoftwareUpdateRequested

    // qmllint disable unqualified
    greeter: Greeter {
        request: {
            switch (sdtype) {
            case ShutdownType.ShutdownTypeDefault:
                return "choose";
            case ShutdownType.ShutdownTypeReboot:
                return "restart";
            case ShutdownType.ShutdownTypeHalt:
                return "shutdown";
            default:
                return "logout";
            }
        }
        mayShutDown: maysd
        mayLogOut: canLogout
        maySleep: spdMethods.SuspendState
        mayHibernate: spdMethods.HibernateState
        uefi: isUefi
        updatePending: softwareUpdatePending
        firmwareSetupNext: rebootToFirmwareSetup
        bootLoaderMenuNext: rebootToBootLoaderMenu
        bootLoaderEntryNext: rebootToBootLoaderEntry

        function lock(): void {
            root.lockScreenRequested();
        }
        function logOut(): void {
            root.logoutRequested();
        }
        // Solid's PowerManagement::SleepState, which suspendRequested() takes.
        function sleep(): void {
            root.suspendRequested(2);
        }
        function hibernate(): void {
            root.suspendRequested(4);
        }
        function restart(update: bool): void {
            update ? root.rebootUpdateRequested() : root.rebootRequested();
        }
        function shutDown(update: bool): void {
            update ? root.haltUpdateRequested() : root.haltRequested();
        }
        function cancel(): void {
            root.cancelRequested();
        }
    }
    // qmllint enable unqualified
}
