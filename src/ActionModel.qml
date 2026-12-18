// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick

// What the screen offers, in the order it offers it, and which action is
// selected when it opens. Every layout shows this model, so they differ
// only in how they look.
QtObject {
    id: model

    // What the greeter offers, from its adapter.
    required property Greeter greeter
    required property var platform
    required property Settings settings

    // How the screen was opened: "choose" (Ctrl+Alt+Del), or the action
    // chosen in the application launcher: "logout", "restart", "shutdown".
    readonly property string request: greeter.request

    readonly property var session: [
        offer("lock", platform.canLock,
              i18nd(Translation.domain, "Lock"), "system-lock-screen"),
        // Next after Lock, as on Windows' Ctrl+Alt+Del screen: one Down or
        // Tab from Lock, selected when the screen opens, has to reach this
        // and not Log Out. Switching locks the session first, so not without Lock.
        offer("switchUser", platform.canLock && platform.canSwitchUser,
              i18nd(Translation.domain, "Switch User"), "system-switch-user"),
        offer("logout", greeter.mayLogOut,
              i18nd(Translation.plasmaDomain, "&Log Out"), "system-log-out"),
    ].filter(Boolean)

    readonly property var tools: [
        offer("password", platform.canChangePassword && settings.showChangePassword,
              i18nd(Translation.domain, "Change Password"), "password-copy"),
        offer("monitor", platform.canOpenSystemMonitor && settings.showSystemMonitor,
              i18nd(Translation.domain, "System Monitor"), "view-statistics"),
    ].filter(Boolean)

    readonly property var power: {
        const mayShutDown = greeter.mayShutDown;
        const update = greeter.updatePending;
        return [
            offer("sleep", greeter.maySleep,
                  i18ndc(Translation.plasmaDomain, "Suspend to RAM", "Slee&p"), "system-suspend"),
            offer("hibernate", greeter.mayHibernate,
                  i18nd(Translation.plasmaDomain, "&Hibernate"), "system-suspend-hibernate"),
            offer("restart", mayShutDown,
                  update ? i18ndc(Translation.plasmaDomain, "@action:button Keep short", "Install Updates and Restart") : i18nd(Translation.plasmaDomain, "&Restart"),
                  update ? "system-reboot-update" : "system-reboot"),
            offer("restartPlain", mayShutDown && update, i18nd(Translation.plasmaDomain, "&Restart"), "system-reboot"),
            offer("shutdown", mayShutDown,
                  update ? i18ndc(Translation.plasmaDomain, "@action:button Keep short", "Install Updates and Shut Down") : i18nd(Translation.plasmaDomain, "&Shut Down"),
                  update ? "system-shutdown-update" : "system-shutdown"),
            offer("shutdownPlain", mayShutDown && update, i18nd(Translation.plasmaDomain, "&Shut Down"), "system-shutdown"),
        ].filter(Boolean);
    }

    readonly property var firmware: offer("firmware",
                                          greeter.mayShutDown && greeter.uefi && platform.canRestartToFirmware && settings.showRestartToFirmware,
                                          i18nd(Translation.domain, "Restart to UEFI Firmware Settings"), "system-reboot")

    // Beside the notice that the next restart enters the firmware settings:
    // a restart into them cancelled on its way (an app's unsaved work)
    // leaves logind's flag set for whatever restart comes next.
    // "Undo" alone, beside its notice, says enough to the eye; not to a
    // screen reader moving from button to button.
    readonly property var undoFirmware: offer("undoFirmware", greeter.firmwareSetupNext && platform.canUndoRestartToFirmware,
                                              i18ndc(Translation.domain, "@action:button Restart normally instead of into the firmware settings", "Undo"), "edit-undo")

    // The gear beside Cancel; not one of the actions, so never selected.
    readonly property var configure: offer("configure", platform.canOpenSettings,
                                           i18nd(Translation.domain, "Logout Screen Plus Settings"), "configure")

    readonly property string cancelText: i18nd(Translation.plasmaDomain, "&Cancel")

    readonly property var all: session.concat(tools, power, firmware ? [firmware] : [])

    // The action selected when the screen opens. From the launcher, the
    // action chosen there; from Ctrl+Alt+Del, the setting. When this computer
    // does not offer that (no Hibernate, say), Lock, else the
    // first action offered.
    readonly property string preselected: {
        const wanted = request === "choose" ? defaultKeys[settings.defaultAction] : request;
        for (const key of [wanted, "lock"]) {
            if (all.some(action => action.key === key)) {
                return key;
            }
        }
        return all.length > 0 ? all[0].key : "cancel";
    }

    // Seconds before the action chosen in the launcher runs; 0 for none.
    readonly property int countdown: request === "choose" ? 0 : settings.countdown

    readonly property var defaultKeys: ({
            [DefaultAction.Lock]: "lock",
            [DefaultAction.LogOut]: "logout",
            [DefaultAction.Sleep]: "sleep",
            [DefaultAction.Hibernate]: "hibernate",
            [DefaultAction.Restart]: "restart",
            [DefaultAction.ShutDown]: "shutdown"
        })

    function offer(key: string, offered: bool, text: string, icon: string): var {
        return offered ? {
            key: key,
            text: text,
            icon: icon
        } : null;
    }
}
