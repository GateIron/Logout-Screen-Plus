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
    // screen reader moving from button to button, which hears its name.
    readonly property var undoFirmware: greeter.firmwareSetupNext && platform.canUndoRestartToFirmware ? {
        key: "undoFirmware",
        text: i18ndc(Translation.domain, "@action:button Restart normally instead of into the firmware settings", "Undo"),
        icon: "edit-undo",
        name: i18nd(Translation.domain, "Undo the restart into the firmware settings")
    } : null

    // Beside the notice that programs hold off the action asked for.
    readonly property var cancelWaiting: offer("cancelWaiting", true, i18nd(Translation.domain, "Cancel Waiting"), "dialog-cancel")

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

    // Which of logind's operations an action asks for, as programs can hold
    // each off: "restart", "shutdown", "sleep", "hibernate", or "" for none.
    function operation(key: string): string {
        switch (key) {
        case "restart":
        case "restartPlain":
        case "firmware":
            return "restart";
        case "shutdown":
        case "shutdownPlain":
            return "shutdown";
        case "sleep":
        case "hibernate":
            return key;
        default:
            return "";
        }
    }

    // The programs holding off an action, each as {who, why}.
    function holders(key: string): var {
        switch (operation(key)) {
        case "restart":
        case "shutdown":
            return platform.shutdownHolders;
        case "sleep":
        case "hibernate":
            return platform.sleepHolders;
        default:
            return [];
        }
    }

    // Beside the notice that programs hold off an action: the action, once they finish.
    function whenFinished(key: string): var {
        switch (operation(key)) {
        case "restart":
            return offer("whenFinished", true, i18nd(Translation.domain, "Restart When Finished"), "system-reboot");
        case "shutdown":
            return offer("whenFinished", true, i18nd(Translation.domain, "Shut Down When Finished"), "system-shutdown");
        case "sleep":
            return offer("whenFinished", true, i18nd(Translation.domain, "Sleep When Finished"), "system-suspend");
        case "hibernate":
            return offer("whenFinished", true, i18nd(Translation.domain, "Hibernate When Finished"), "system-suspend-hibernate");
        default:
            return null;
        }
    }

    function offer(key: string, offered: bool, text: string, icon: string): var {
        return offered ? {
            key: key,
            text: text,
            icon: icon
        } : null;
    }
}
