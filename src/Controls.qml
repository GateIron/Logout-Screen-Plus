// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

pragma ComponentBehavior: Bound

import QtQuick
import org.kde.kirigami as Kirigami

// The screen's controls in the chosen layout, with the countdown and what
// each action does. Logout.qml forwards the requests to the greeter.
FocusScope {
    id: root

    required property var greeter
    required property var platform
    required property Settings settings
    required property int layout

    signal logoutRequested
    signal haltRequested
    signal haltUpdateRequested
    signal suspendRequested(int spdMethod)
    signal rebootRequested
    signal rebootUpdateRequested
    signal cancelRequested
    signal lockScreenRequested

    readonly property ActionModel actions: ActionModel {
        greeter: root.greeter
        platform: root.platform
        settings: root.settings
    }

    property int remaining: actions.countdown
    // Why the last action the machine was asked for did not happen, if it did not.
    property string failure
    readonly property bool countingDown: countdownTimer.running

    // Solid's PowerManagement::SleepState, which suspendRequested() takes.
    readonly property int suspendToRam: 2
    readonly property int suspendToDisk: 4

    function stopCountdown(): void {
        countdownTimer.stop();
    }

    function trigger(key: string): void {
        stopCountdown();
        failure = "";
        switch (key) {
        case "lock":
            lockScreenRequested();
            break;
        case "logout":
            logoutRequested();
            break;
        case "sleep":
            suspendRequested(suspendToRam);
            break;
        case "hibernate":
            suspendRequested(suspendToDisk);
            break;
        case "restart":
            greeter.updatePending ? rebootUpdateRequested() : rebootRequested();
            break;
        case "restartPlain":
            rebootRequested();
            break;
        case "shutdown":
            greeter.updatePending ? haltUpdateRequested() : haltRequested();
            break;
        case "shutdownPlain":
            haltRequested();
            break;
        case "firmware":
            platform.restartToFirmware();
            break;
        case "password":
            platform.changePassword();
            break;
        case "monitor":
            platform.openSystemMonitor();
            break;
        default:
            cancelRequested();
        }
    }

    anchors.fill: parent
    focus: true

    Kirigami.Theme.inherit: false
    Kirigami.Theme.colorSet: Kirigami.Theme.Complementary

    Keys.onPressed: stopCountdown()

    Connections {
        target: root.platform

        function onReadyToRestart(): void {
            root.rebootRequested();
        }

        function onLaunched(): void {
            root.cancelRequested();
        }

        function onFailed(message: string): void {
            root.failure = message;
        }
    }

    Timer {
        id: countdownTimer
        interval: 1000
        repeat: true
        // Only the launcher's own action: when the machine does not offer it,
        // the selection falls back, and nobody chose that.
        running: root.actions.countdown > 0 && root.actions.preselected === root.actions.request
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
