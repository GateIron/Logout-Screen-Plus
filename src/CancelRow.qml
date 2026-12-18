// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

// Cancel, where the layout puts it, and at the other end of its row the
// gear that opens this screen's page in System Settings.
Item {
    id: row

    required property Controls controls
    // Cancel in the middle of the row rather than at its left.
    property bool centred: false
    // Cancel itself, for the layout to size and style.
    readonly property alias cancel: cancelButton

    readonly property real gearWidth: gear.active ? gear.implicitWidth + Kirigami.Units.largeSpacing : 0

    // Centred, Cancel keeps clear of the gear on both sides, so that it
    // stays in the middle.
    implicitWidth: cancelButton.width + (centred ? 2 : 1) * gearWidth
    implicitHeight: Math.max(cancelButton.implicitHeight, gear.implicitHeight)

    ActionButton {
        id: cancelButton
        controls: row.controls
        anchors.left: row.centred ? undefined : parent.left
        anchors.horizontalCenter: row.centred ? parent.horizontalCenter : undefined
        anchors.verticalCenter: parent.verticalCenter
    }

    Loader {
        id: gear
        active: row.controls.actions.configure !== null
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        sourceComponent: ActionButton {
            controls: row.controls
            entry: row.controls.actions.configure
            display: QQC2.AbstractButton.IconOnly
            iconSize: Kirigami.Units.iconSizes.smallMedium
        }
    }
}
