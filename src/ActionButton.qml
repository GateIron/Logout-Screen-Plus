// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

// An action as a word, optionally with its icon, or as its icon alone with
// the word as a tooltip (display: IconOnly). Enter and Space run it, as do
// Alt and its accelerator when the word shows; the arrow keys move through
// the actions as Tab and Shift+Tab do.
QQC2.AbstractButton {
    id: button

    required property Controls controls
    // An action from ActionModel, or none for Cancel. With a name, a screen
    // reader hears that in place of the words shown; with a description,
    // that after them.
    property var entry: null
    // Times the default font size. Not Kirigami.Heading's levels: those are
    // a few fixed steps made for page titles, while each layout here tunes
    // its sizes against the others so that every screen in screenrender's
    // cases fits.
    property real size: 1.8
    property int iconSize: 0 // 0: no icon
    property int alignment: Qt.AlignLeft
    property real textOpacity: 1
    property bool framed: false

    readonly property string actionKey: entry ? entry.key : "cancel"
    // The words without their accelerator marks, "&Log Out" and "ログアウト(&L)" alike.
    readonly property string label: Kirigami.MnemonicData.plainTextLabel
    readonly property bool iconOnly: display === QQC2.AbstractButton.IconOnly

    function moveFocus(forward: bool): void {
        nextItemInFocusChain(forward).forceActiveFocus(forward ? Qt.TabFocusReason : Qt.BacktabFocusReason);
    }

    objectName: "action-" + actionKey
    text: entry ? entry.text : controls.actions.cancelText
    focus: actionKey === controls.actions.preselected
    activeFocusOnTab: true
    padding: Kirigami.Units.largeSpacing
    leftPadding: iconOnly ? padding : Kirigami.Units.gridUnit * 0.75
    rightPadding: iconOnly ? padding : Kirigami.Units.gridUnit * 0.75

    Accessible.name: entry?.name ?? label
    Accessible.description: entry?.description ?? ""

    QQC2.ToolTip.text: label
    QQC2.ToolTip.visible: iconOnly && (hovered || visualFocus)
    QQC2.ToolTip.delay: hovered ? Kirigami.Units.toolTipDelay : 0

    // No accelerator nobody can see.
    Kirigami.MnemonicData.enabled: enabled && visible && !iconOnly
    Kirigami.MnemonicData.controlType: Kirigami.MnemonicData.SecondaryControl
    Kirigami.MnemonicData.label: text

    onClicked: controls.trigger(actionKey)

    Keys.onPressed: event => {
        controls.stopCountdown();
        switch (event.key) {
        case Qt.Key_Return:
        case Qt.Key_Enter:
            button.animateClick();
            break;
        case Qt.Key_Down:
            button.moveFocus(true);
            break;
        case Qt.Key_Up:
            button.moveFocus(false);
            break;
        // Mirroring turns the screen round but not the order of the focus
        // chain, so in a right-to-left language Left goes forward.
        case Qt.Key_Right:
            button.moveFocus(!button.LayoutMirroring.enabled);
            break;
        case Qt.Key_Left:
            button.moveFocus(button.LayoutMirroring.enabled);
            break;
        default:
            return;
        }
        event.accepted = true;
    }

    // Plasma's words bring their own accelerators, which the button takes
    // itself; ours get one from Kirigami.
    Shortcut {
        enabled: !/&[^&]/.test(button.text)
        sequence: button.Kirigami.MnemonicData.sequence
        onActivated: button.animateClick()
    }

    Connections {
        target: button.controls

        function onFocusRequested(key: string): void {
            if (button.actionKey === key) {
                button.forceActiveFocus(Qt.TabFocusReason);
            }
        }
    }

    contentItem: RowLayout {
        spacing: Kirigami.Units.largeSpacing

        // Fillers, not a filling label: a label that fills drifts to the
        // middle once it is capped at its own width.
        Item {
            Layout.fillWidth: true
            visible: button.alignment !== Qt.AlignLeft && !button.iconOnly
        }
        Kirigami.Icon {
            visible: button.iconSize > 0 && button.entry !== null
            source: button.entry ? button.entry.icon : ""
            Layout.preferredWidth: button.iconSize
            Layout.preferredHeight: button.iconSize
        }
        QQC2.Label {
            visible: !button.iconOnly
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
            visible: button.alignment !== Qt.AlignRight && !button.iconOnly
        }
    }

    background: FocusFrame {
        control: button
        framed: button.framed
    }
}
