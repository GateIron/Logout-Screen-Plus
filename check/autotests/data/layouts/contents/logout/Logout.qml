// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

// Knows two layouts, chosen by an initial property, and reports any other.
// The greeter supplies its names as context properties.
// qmllint disable unqualified
import QtQuick

Item {
    required property string layout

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

    Component.onCompleted: {
        if (!["first", "second"].includes(layout)) {
            console.error("unknown layout " + layout);
        }
    }

    Text {
        text: [maysd, sdtype, ShutdownType.ShutdownTypeDefault, ShutdownType.ShutdownTypeNone, ShutdownType.ShutdownTypeReboot,
            ShutdownType.ShutdownTypeHalt, ShutdownType.ShutdownTypeLogout, spdMethods.StandbyState, spdMethods.SuspendState,
            spdMethods.HibernateState, canLogout, rebootToFirmwareSetup, isUefi, rebootToBootLoaderMenu, rebootToBootLoaderEntry,
            softwareUpdatePending, i18nd("plasma_shell_org.kde.plasma.desktop", "&Cancel")].join(" ")
    }
}
