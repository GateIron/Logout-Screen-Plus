// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

// Takes every name the greeter gives a logout screen.
// The greeter supplies its names as context properties.
// qmllint disable unqualified
import QtQuick

Item {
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

    Text {
        text: [maysd, sdtype, ShutdownType.ShutdownTypeDefault, ShutdownType.ShutdownTypeNone, ShutdownType.ShutdownTypeReboot,
            ShutdownType.ShutdownTypeHalt, ShutdownType.ShutdownTypeLogout, spdMethods.StandbyState, spdMethods.SuspendState,
            spdMethods.HibernateState, canLogout, rebootToFirmwareSetup, isUefi, rebootToBootLoaderMenu, rebootToBootLoaderEntry,
            softwareUpdatePending, i18nd("plasma_shell_org.kde.plasma.desktop", "&Cancel")].join(" ")
    }
}
