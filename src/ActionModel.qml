// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick

// What the screen offers, in the order it offers it, and which action is
// selected when it opens. Every layout shows this model, so they differ
// only in how they look.
QtObject {
    id: model

    // The greeter's values, as Logout.qml reads them.
    required property var greeter
    required property var platform
    required property Settings settings

    // How the screen was opened: "choose" (Ctrl+Alt+Del), or the action
    // chosen in the application launcher: "logout", "restart", "shutdown".
    readonly property string request: greeter.request

    readonly property var session: [
        offer("lock", platform.canLock && settings.showLockOrSwitchUser,
              platform.canSwitchUser ? i18nd(Translation.domain, "Lock or Switch User") : i18nd(Translation.domain, "Lock"), "system-lock-screen"),
        offer("logout", greeter.mayLogOut && (settings.showLogOut || request === "logout"),
              i18nd(Translation.plasmaDomain, "&Log Out"), "system-log-out"),
    ].filter(Boolean)

    readonly property var tools: [
        offer("password", platform.canChangePassword && settings.showChangePassword,
              i18nd(Translation.domain, "Change Password"), "password-copy"),
        offer("monitor", platform.canOpenSystemMonitor && settings.showSystemMonitor,
              i18nd(Translation.domain, "System Monitor"), "view-statistics"),
    ].filter(Boolean)

    readonly property var power: {
        const restart = greeter.mayShutDown && (settings.showRestart || request === "restart");
        const shutDown = greeter.mayShutDown && (settings.showShutDown || request === "shutdown");
        const update = greeter.updatePending;
        return [
            offer("sleep", greeter.maySleep && settings.showSleep,
                  i18ndc(Translation.plasmaDomain, "Suspend to RAM", "Slee&p"), "system-suspend"),
            offer("hibernate", greeter.mayHibernate && settings.showHibernate,
                  i18nd(Translation.plasmaDomain, "&Hibernate"), "system-suspend-hibernate"),
            offer("restart", restart,
                  update ? i18ndc(Translation.plasmaDomain, "@action:button Keep short", "Install Updates and Restart") : i18nd(Translation.plasmaDomain, "&Restart"),
                  update ? "system-reboot-update" : "system-reboot"),
            offer("restartPlain", restart && update, i18nd(Translation.plasmaDomain, "&Restart"), "system-reboot"),
            offer("shutdown", shutDown,
                  update ? i18ndc(Translation.plasmaDomain, "@action:button Keep short", "Install Updates and Shut Down") : i18nd(Translation.plasmaDomain, "&Shut Down"),
                  update ? "system-shutdown-update" : "system-shutdown"),
            offer("shutdownPlain", shutDown && update, i18nd(Translation.plasmaDomain, "&Shut Down"), "system-shutdown"),
        ].filter(Boolean);
    }

    readonly property var firmware: offer("firmware",
                                          greeter.mayShutDown && greeter.uefi && platform.canRestartToFirmware && settings.showRestartToFirmware,
                                          i18nd(Translation.domain, "Restart to UEFI Firmware Settings"), "system-reboot")

    readonly property string cancelText: i18nd(Translation.plasmaDomain, "&Cancel")

    readonly property var all: session.concat(tools, power, firmware ? [firmware] : [])

    // The action selected when the screen opens. From the launcher, the
    // action chosen there; from Ctrl+Alt+Del, the setting (falling back to
    // Lock or Switch User when hidden), else the first action offered.
    readonly property string preselected: {
        const wanted = request === "choose" ? defaultKeys[effectiveDefaultAction.value] : request;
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
            [DefaultAction.LockOrSwitchUser]: "lock",
            [DefaultAction.LogOut]: "logout",
            [DefaultAction.Sleep]: "sleep",
            [DefaultAction.Hibernate]: "hibernate",
            [DefaultAction.Restart]: "restart",
            [DefaultAction.ShutDown]: "shutdown"
        })

    readonly property EffectiveDefaultAction effectiveDefaultAction: EffectiveDefaultAction {
        settings: model.settings
    }

    function offer(key: string, offered: bool, text: string, icon: string): var {
        return offered ? {
            key: key,
            text: text,
            icon: icon
        } : null;
    }
}
