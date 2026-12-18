// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

// As Windows' Ctrl+Alt+Del screen: who is signed in and the session
// actions as a list of words in the middle, Cancel below them, power in
// the bottom-right corner.
FocusScope {
    id: layout

    objectName: "WindowsInspired"

    required property Controls controls
    readonly property real gu: Kirigami.Units.gridUnit
    readonly property real groupGap: Math.min(gu * 2.5, height / 20)

    ColumnLayout {
        id: column
        objectName: "group"
        width: Math.min(layout.width - 2 * layout.gu, Math.max(implicitWidth, layout.gu * 22))
        x: (layout.width - width) / 2
        // Centred, but never down into the power actions in the corner.
        y: Math.max(layout.gu, Math.min((layout.height - height) / 2, power.y - height - layout.gu * 2))
        spacing: Kirigami.Units.smallSpacing

        UserName {
            controls: layout.controls
            Layout.fillWidth: true
            Layout.leftMargin: layout.gu * 0.75
            Layout.bottomMargin: Kirigami.Units.largeSpacing
        }
        Messages {
            controls: layout.controls
            Layout.fillWidth: true
            Layout.leftMargin: layout.gu * 0.75
        }
        Item {
            Layout.preferredHeight: layout.groupGap
        }
        Repeater {
            model: layout.controls.actions.session
            ActionButton {
                required property var modelData
                controls: layout.controls
                entry: modelData
                Layout.fillWidth: true
            }
        }
        Item {
            Layout.preferredHeight: Kirigami.Units.largeSpacing
            visible: layout.controls.actions.tools.length > 0
        }
        Repeater {
            model: layout.controls.actions.tools
            ActionButton {
                required property var modelData
                controls: layout.controls
                entry: modelData
                Layout.fillWidth: true
            }
        }
        Item {
            Layout.preferredHeight: layout.groupGap
        }
        CancelRow {
            controls: layout.controls
            cancel.size: 1.2
            cancel.framed: true
            cancel.alignment: Qt.AlignHCenter
            cancel.width: Math.max(cancel.implicitWidth, layout.gu * 8)
            Layout.fillWidth: true
        }
    }

    ColumnLayout {
        id: power
        objectName: "group"
        anchors {
            right: parent.right
            bottom: parent.bottom
            margins: layout.gu * 1.5
        }
        spacing: Kirigami.Units.smallSpacing

        Repeater {
            model: layout.controls.actions.firmware ? [layout.controls.actions.firmware] : []
            ActionButton {
                required property var modelData
                controls: layout.controls
                entry: modelData
                size: 1.0
                textOpacity: 0.85
                Layout.alignment: Qt.AlignRight
            }
        }
        PowerRow {
            controls: layout.controls
            maximumWidth: layout.width - 3 * layout.gu
            Layout.alignment: Qt.AlignRight
        }
    }
}
