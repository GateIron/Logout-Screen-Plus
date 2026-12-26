// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

// The countdown and the warnings, in Plasma's words and translations.
ColumnLayout {
    id: messages

    required property Controls controls
    property int alignment: Text.AlignLeft

    readonly property Greeter greeter: controls.greeter
    // Plasma's words, as on Plasma's own screen.
    readonly property string plasma: Translation.plasmaDomain
    readonly property string countdown: controls.countingDown ? countdownText() : ""
    readonly property var holders: controls.holders
    // Each with the action offered beside it, if any. Not the countdown: a
    // Repeater over an array remakes every row when the array changes, and
    // a button remade each second loses a click that spans the tick.
    readonly property var lines: [
        line(controls.platform.otherUsers > 0 ? i18ndp(plasma, "One other user is currently logged in. If the computer is shut down or restarted, that user may lose work.", "%1 other users are currently logged in. If the computer is shut down or restarted, those users may lose work.", controls.platform.otherUsers) : "", null),
        line(greeter.firmwareSetupNext && !controls.restartToFirmwareUndone ? (greeter.uefi ? i18nd(plasma, "When restarted, the computer will enter UEFI firmware settings.") : i18nd(plasma, "When restarted, the computer will enter the firmware setup screen.")) : "", controls.actions.undoFirmware),
        line(greeter.bootLoaderMenuNext ? i18nd(plasma, "When restarted, the computer will enter the boot loader menu.") : "", null),
        line(greeter.bootLoaderEntryNext !== "" ? i18ndc(plasma, "%1 is a boot loader entry", "When restarted, the computer will switch to %1.", greeter.bootLoaderEntryNext) : "", null)
    ].filter(line => line.text !== "")

    function line(text: string, action: var): var {
        return { text: text, action: action };
    }

    // Beside the programs holding off the action asked for: When Finished,
    // or while waiting, Cancel Waiting.
    function heldOffer(): var {
        const offer = controls.waiting ? controls.actions.cancelWaiting : controls.actions.whenFinished(controls.heldAction);
        // The notice it answers, for a screen reader that comes to the
        // button without reading the notice.
        return offer && Object.assign({ description: [heldText()].concat(holders.map(holderText)).join("\n") }, offer);
    }

    // What the programs holding off the action asked for keep from happening, or what happens once they finish.
    function heldText(): string {
        const count = holders.length;
        if (count === 0) {
            return "";
        }
        const operation = controls.actions.operation(controls.heldAction);
        if (!controls.waiting) {
            return operation === "restart" || operation === "shutdown"
                ? i18ndp(Translation.domain, "The computer cannot shut down or restart until this program finishes:", "The computer cannot shut down or restart until these %1 programs finish:", count)
                : i18ndp(Translation.domain, "The computer cannot sleep or hibernate until this program finishes:", "The computer cannot sleep or hibernate until these %1 programs finish:", count);
        }
        switch (operation) {
        case "restart":
            return i18ndp(Translation.domain, "The computer will restart when this program finishes:", "The computer will restart when these %1 programs finish:", count);
        case "shutdown":
            return i18ndp(Translation.domain, "The computer will shut down when this program finishes:", "The computer will shut down when these %1 programs finish:", count);
        case "sleep":
            return i18ndp(Translation.domain, "The computer will sleep when this program finishes:", "The computer will sleep when these %1 programs finish:", count);
        default:
            return i18ndp(Translation.domain, "The computer will hibernate when this program finishes:", "The computer will hibernate when these %1 programs finish:", count);
        }
    }

    // Either may be empty: logind takes whatever the program gives.
    function holderText(holder: var): string {
        if (holder.who !== "" && holder.why !== "") {
            return i18ndc(Translation.domain, "%1 is a program, %2 what it is doing", "%1: %2", holder.who, holder.why);
        }
        return holder.who + holder.why || i18ndc(Translation.domain, "A program holding off shutting down or sleep, which gives no name", "Unnamed program");
    }

    function countdownText(): string {
        const seconds = controls.remaining;
        const update = greeter.updatePending;
        switch (controls.actions.request) {
        case "restart":
            return update ? i18ndp(plasma, "Installing software updates and restarting in 1 second", "Installing software updates and restarting in %1 seconds", seconds) : i18ndp(plasma, "Restarting in 1 second", "Restarting in %1 seconds", seconds);
        case "shutdown":
            return update ? i18ndp(plasma, "Installing software updates and shutting down in 1 second", "Installing software updates and shutting down in %1 seconds", seconds) : i18ndp(plasma, "Shutting down in 1 second", "Shutting down in %1 seconds", seconds);
        default:
            return i18ndp(plasma, "Logging out in 1 second", "Logging out in %1 seconds", seconds);
        }
    }

    // A screen reader hears the countdown when it starts and near its end.
    function announceCountdown(): void {
        if (controls.countingDown) {
            Accessible.announce(countdownText());
        }
    }

    spacing: Kirigami.Units.largeSpacing
    visible: countdown !== "" || controls.heldAction !== "" || lines.length > 0 || controls.failure !== ""

    Component.onCompleted: announceCountdown()

    Connections {
        target: messages.controls

        function onRemainingChanged(): void {
            if (messages.controls.remaining === 10) {
                messages.announceCountdown();
            }
        }
    }

    // What the machine refused, if it refused the last thing asked of it.
    QQC2.Label {
        objectName: "failure"
        visible: messages.controls.failure !== ""
        text: messages.controls.failure
        color: Kirigami.Theme.negativeTextColor
        font.pointSize: Kirigami.Theme.defaultFont.pointSize * 1.1
        wrapMode: Text.WordWrap
        horizontalAlignment: messages.alignment
        Layout.fillWidth: true
        Layout.preferredWidth: Kirigami.Units.gridUnit * 16
        Accessible.role: Accessible.AlertMessage
    }

    QQC2.Label {
        objectName: "countdown"
        visible: text !== ""
        text: messages.countdown
        color: Kirigami.Theme.textColor
        font.pointSize: Kirigami.Theme.defaultFont.pointSize * 1.3
        wrapMode: Text.WordWrap
        horizontalAlignment: messages.alignment
        Layout.fillWidth: true
        Layout.preferredWidth: Kirigami.Units.gridUnit * 16
    }

    // What the action asked for waits on. Apart from the other notices, so
    // that a program taking or releasing a lock does not remake the button
    // and take the keyboard from it.
    Notice {
        visible: messages.controls.heldAction !== ""
        text: messages.heldText()
    }
    RowLayout {
        visible: messages.controls.heldAction !== ""
        spacing: Kirigami.Units.largeSpacing
        Layout.fillWidth: true
        Layout.preferredWidth: Kirigami.Units.gridUnit * 16

        ColumnLayout {
            spacing: Kirigami.Units.largeSpacing
            Layout.fillWidth: true

            Repeater {
                model: messages.holders
                Notice {
                    required property var modelData
                    objectName: "holder"
                    text: messages.holderText(modelData)
                    // A program names itself and its reason, in anything it likes.
                    textFormat: Text.PlainText
                    wrapMode: Text.Wrap
                }
            }
        }
        Loader {
            active: messages.controls.heldAction !== ""
            sourceComponent: ActionButton {
                controls: messages.controls
                entry: messages.heldOffer()
                size: 1.1
                framed: true
                // Never preselected, and not bound to whether it is: turning
                // into Cancel Waiting would drop the keyboard.
                focus: false
            }
        }
    }

    Repeater {
        model: messages.lines

        RowLayout {
            id: line

            required property var modelData

            spacing: Kirigami.Units.largeSpacing
            Layout.fillWidth: true
            Layout.preferredWidth: Kirigami.Units.gridUnit * 16

            Notice {
                text: line.modelData.text
            }
            Loader {
                active: line.modelData.action !== null
                sourceComponent: ActionButton {
                    controls: messages.controls
                    entry: line.modelData.action
                    size: 1.1
                    framed: true
                }
            }
        }
    }

    component Notice: QQC2.Label {
        color: Kirigami.Theme.textColor
        font.pointSize: Kirigami.Theme.defaultFont.pointSize * 1.1
        font.italic: true
        wrapMode: Text.WordWrap
        horizontalAlignment: messages.alignment
        Layout.fillWidth: true
    }
}
