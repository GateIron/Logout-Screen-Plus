// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

pragma ComponentBehavior: Bound

import QtQuick
import org.kde.kirigami as Kirigami

// The screen's controls in the chosen layout, with the countdown and what
// each action does.
FocusScope {
    id: root

    required property Greeter greeter
    required property var platform
    required property Settings settings
    required property int layout

    readonly property ActionModel actions: ActionModel {
        greeter: root.greeter
        platform: root.platform
        settings: root.settings
    }

    property int remaining: actions.countdown
    // A second; the screen's tests shorten it, as they would wait for the
    // countdown otherwise.
    property int tickInterval: 1000
    // Why the last action the machine was asked for did not happen, if it did not.
    property string failure
    // The next restart is an ordinary one again, whatever the greeter was told.
    property bool restartToFirmwareUndone
    readonly property bool countingDown: countdownTimer.running
    // Part of the timer's binding rather than its stop(), which would last
    // only until any of the binding's inputs changed and restarted it.
    property bool countdownStopped
    // The action last asked for; from the launcher, its action until then.
    property string asked: actions.request !== "choose" && actions.preselected === actions.request ? actions.request : ""
    // The programs holding it off, each as {who, why}.
    readonly property var holders: actions.holders(asked)
    // That action while they do, else "".
    readonly property string heldAction: holders.length > 0 ? asked : ""
    // It runs once nothing holds it off.
    property bool waiting

    // To an action's button: When Finished as it comes in answer to the
    // action asked for, or the preselected one when the one with the
    // keyboard goes.
    signal focusRequested(string key)

    function stopCountdown(): void {
        countdownStopped = true;
    }

    function trigger(key: string): void {
        stopCountdown();
        failure = "";
        switch (key) {
        case "whenFinished":
            waiting = true;
            return;
        case "cancelWaiting":
            waiting = false;
            return;
        }
        // Only an action programs can hold off replaces the one asked for:
        // Undo or System Monitor leaves a wait as it was, and so does the
        // same action again.
        if (actions.operation(key) !== "" && key !== asked) {
            waiting = false;
            asked = key;
        }
        // Not asked of the greeter while held off: logind would refuse it
        // with nothing on the screen to say so.
        if (actions.holders(key).length === 0) {
            run(key);
        }
    }

    function run(key: string): void {
        switch (key) {
        case "lock":
            greeter.lock();
            break;
        case "switchUser":
            platform.switchUser();
            break;
        case "logout":
            greeter.logOut();
            break;
        case "sleep":
            greeter.sleep();
            break;
        case "hibernate":
            greeter.hibernate();
            break;
        case "restart":
            greeter.restart(greeter.updatePending);
            break;
        case "restartPlain":
            greeter.restart(false);
            break;
        case "shutdown":
            greeter.shutDown(greeter.updatePending);
            break;
        case "shutdownPlain":
            greeter.shutDown(false);
            break;
        case "firmware":
            platform.restartToFirmware();
            break;
        case "undoFirmware":
            platform.undoRestartToFirmware();
            break;
        case "password":
            platform.changePassword();
            break;
        case "monitor":
            platform.openSystemMonitor();
            break;
        case "configure":
            platform.openSettings();
            break;
        default:
            greeter.cancel();
        }
    }

    anchors.fill: parent
    focus: true

    Kirigami.Theme.inherit: false
    Kirigami.Theme.colorSet: Kirigami.Theme.Complementary

    Keys.onPressed: stopCountdown()

    onHeldActionChanged: {
        if (heldAction !== "") {
            // Once When Finished is made: it comes from a binding on the same
            // change, which may not have run yet.
            Qt.callLater(() => focusRequested("whenFinished"));
            return;
        }
        // The notice goes, and with it the keyboard's place.
        focusRequested(actions.preselected);
        if (waiting) {
            waiting = false;
            run(asked);
        }
    }

    Connections {
        target: root.platform

        function onReadyToRestart(): void {
            root.greeter.restart(false);
        }

        function onRestartToFirmwareUndone(): void {
            // Undo goes with its notice, and with it the keyboard's place.
            root.restartToFirmwareUndone = true;
            root.focusRequested(root.actions.preselected);
        }

        // The lock and the login screen are asked for and agreed to.
        function onSwitchedToGreeter(): void {
            root.greeter.cancel();
        }

        function onLaunched(): void {
            root.greeter.cancel();
        }

        function onFailed(message: string): void {
            root.failure = message;
        }
    }

    Timer {
        id: countdownTimer
        interval: root.tickInterval
        repeat: true
        // Only the launcher's own action: when the machine does not offer it,
        // the selection falls back, and nobody chose that.
        // Not while programs hold it off: it would run into a refusal.
        running: !root.countdownStopped && root.heldAction === "" && root.actions.countdown > 0 && root.actions.preselected === root.actions.request
        onTriggered: {
            root.remaining--;
            if (root.remaining <= 0) {
                root.trigger(root.actions.preselected);
            }
        }
    }

    Loader {
        anchors.fill: parent
        focus: true
        sourceComponent: {
            switch (root.layout) {
            case Layout.WindowsInspired:
                return windowsInspired;
            case Layout.CachyOSInspired:
                return cachyOSInspired;
            default:
                return sideBySide;
            }
        }
    }

    Component {
        id: windowsInspired
        WindowsInspired {
            controls: root
            focus: true
        }
    }
    Component {
        id: sideBySide
        SideBySide {
            controls: root
            focus: true
        }
    }
    Component {
        id: cachyOSInspired
        CachyOSInspired {
            controls: root
            focus: true
        }
    }
}
