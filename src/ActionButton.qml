// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

// An action as a word, optionally with its icon. Enter and Space run it,
// as do Alt and its accelerator; the arrow keys move through the actions as
// Tab and Shift+Tab do.
QQC2.AbstractButton {
    id: button

    required property Controls controls
    // An action from ActionModel, or none for Cancel.
    property var entry: null
    property real size: 1.8 // times the default font size
    property int iconSize: 0 // 0: no icon
    property int alignment: Qt.AlignLeft
    property real textOpacity: 1
    property bool framed: false

    objectName: "action-" + (entry ? entry.key : "cancel")
    text: entry ? entry.text : controls.actions.cancelText
    focus: (entry ? entry.key : "cancel") === controls.actions.preselected
    activeFocusOnTab: true
    padding: Kirigami.Units.largeSpacing
    leftPadding: Kirigami.Units.gridUnit * 0.75
    rightPadding: Kirigami.Units.gridUnit * 0.75

    // The words without their accelerator marks, "&Log Out" and "ログアウト(&L)" alike.
    readonly property string label: Kirigami.MnemonicData.plainTextLabel

    Accessible.name: label

    Kirigami.MnemonicData.enabled: enabled && visible
    Kirigami.MnemonicData.controlType: Kirigami.MnemonicData.SecondaryControl
    Kirigami.MnemonicData.label: text

    // Plasma's words bring their own accelerators, which the button takes
    // itself; ours get one from Kirigami.
    Shortcut {
        enabled: !/&[^&]/.test(button.text)
        sequence: button.Kirigami.MnemonicData.sequence
        onActivated: button.animateClick()
    }

    onClicked: controls.trigger(entry ? entry.key : "cancel")

    Keys.onPressed: event => {
        controls.stopCountdown();
        switch (event.key) {
        case Qt.Key_Return:
        case Qt.Key_Enter:
            button.animateClick();
            break;
        case Qt.Key_Down:
        case Qt.Key_Right:
            button.nextItemInFocusChain(true).forceActiveFocus(Qt.TabFocusReason);
            break;
        case Qt.Key_Up:
        case Qt.Key_Left:
            button.nextItemInFocusChain(false).forceActiveFocus(Qt.BacktabFocusReason);
            break;
        default:
            return;
        }
        event.accepted = true;
    }

    contentItem: RowLayout {
        spacing: Kirigami.Units.largeSpacing

        // Fillers, not a filling label: a label that fills drifts to the
        // middle once it is capped at its own width.
        Item {
            Layout.fillWidth: true
            visible: button.alignment !== Qt.AlignLeft
        }
        Kirigami.Icon {
            visible: button.iconSize > 0 && button.entry !== null
            source: button.entry ? button.entry.icon : ""
            Layout.preferredWidth: button.iconSize
            Layout.preferredHeight: button.iconSize
        }
        QQC2.Label {
            text: button.Kirigami.MnemonicData.richTextLabel
            textFormat: Text.StyledText
            color: Kirigami.Theme.textColor
            opacity: button.textOpacity
            font.pointSize: Kirigami.Theme.defaultFont.pointSize * button.size
            elide: Text.ElideRight
            verticalAlignment: Text.AlignVCenter
            Layout.fillWidth: false
            Layout.maximumWidth: button.availableWidth
        }
        Item {
            Layout.fillWidth: true
            visible: button.alignment !== Qt.AlignRight
        }
    }

    background: FocusFrame {
        control: button
        framed: button.framed
    }
}
