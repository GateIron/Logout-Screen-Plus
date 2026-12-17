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
    readonly property string domain: Translation.plasmaDomain
    readonly property var lines: [
        controls.countingDown ? countdownText() : "",
        controls.platform.otherUsers > 0 ? i18ndp(domain, "One other user is currently logged in. If the computer is shut down or restarted, that user may lose work.", "%1 other users are currently logged in. If the computer is shut down or restarted, those users may lose work.", controls.platform.otherUsers) : "",
        greeter.firmwareSetupNext ? (greeter.uefi ? i18nd(domain, "When restarted, the computer will enter UEFI firmware settings.") : i18nd(domain, "When restarted, the computer will enter the firmware setup screen.")) : "",
        greeter.bootLoaderMenuNext ? i18nd(domain, "When restarted, the computer will enter the boot loader menu.") : "",
        greeter.bootLoaderEntryNext !== "" ? i18ndc(domain, "%1 is a boot loader entry", "When restarted, the computer will switch to %1.", greeter.bootLoaderEntryNext) : ""
    ].filter(Boolean)

    function countdownText(): string {
        const seconds = controls.remaining;
        const update = greeter.updatePending;
        switch (controls.actions.request) {
        case "restart":
            return update ? i18ndp(domain, "Installing software updates and restarting in 1 second", "Installing software updates and restarting in %1 seconds", seconds) : i18ndp(domain, "Restarting in 1 second", "Restarting in %1 seconds", seconds);
        case "shutdown":
            return update ? i18ndp(domain, "Installing software updates and shutting down in 1 second", "Installing software updates and shutting down in %1 seconds", seconds) : i18ndp(domain, "Shutting down in 1 second", "Shutting down in %1 seconds", seconds);
        default:
            return i18ndp(domain, "Logging out in 1 second", "Logging out in %1 seconds", seconds);
        }
    }

    spacing: Kirigami.Units.largeSpacing
    visible: lines.length > 0 || controls.failure !== ""

    // A screen reader hears the countdown when it starts and near its end.
    function announceCountdown(): void {
        if (controls.countingDown) {
            Accessible.announce(countdownText());
        }
    }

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
        text: i18nd(Translation.domain, "That did not work: %1", messages.controls.failure)
        color: Kirigami.Theme.negativeTextColor
        font.pointSize: Kirigami.Theme.defaultFont.pointSize * 1.1
        wrapMode: Text.WordWrap
        horizontalAlignment: messages.alignment
        Layout.fillWidth: true
        Layout.preferredWidth: Kirigami.Units.gridUnit * 16
        Accessible.role: Accessible.AlertMessage
    }

    Repeater {
        model: messages.lines

        QQC2.Label {
            required property string modelData
            required property int index

            Layout.fillWidth: true
            Layout.preferredWidth: Kirigami.Units.gridUnit * 16
            text: modelData
            color: Kirigami.Theme.textColor
            font.pointSize: Kirigami.Theme.defaultFont.pointSize * (index === 0 && messages.controls.countingDown ? 1.3 : 1.1)
            font.italic: !(index === 0 && messages.controls.countingDown)
            wrapMode: Text.WordWrap
            horizontalAlignment: messages.alignment
        }
    }
}
