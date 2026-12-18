// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

// Breaks only with System Monitor shown: a path some people take and
// others do not. The greeter supplies its names as context properties.
// qmllint disable unqualified
import QtQuick
import com.gateiron.logoutscreenplus as LSP

Item {
    readonly property LSP.Settings settings: LSP.Settings {}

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
        if (settings.showSystemMonitor) {
            console.error("broken with System Monitor shown");
        }
    }

    Text {
        text: [maysd, sdtype, ShutdownType.ShutdownTypeDefault, ShutdownType.ShutdownTypeNone, ShutdownType.ShutdownTypeReboot,
            ShutdownType.ShutdownTypeHalt, ShutdownType.ShutdownTypeLogout, spdMethods.StandbyState, spdMethods.SuspendState,
            spdMethods.HibernateState, canLogout, rebootToFirmwareSetup, isUefi, rebootToBootLoaderMenu, rebootToBootLoaderEntry,
            softwareUpdatePending, i18nd("plasma_shell_org.kde.plasma.desktop", "&Cancel")].join(" ")
    }
}
