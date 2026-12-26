// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

// Plasma's look with Windows' split: who is signed in and the session
// actions centred, power as large icons in a row along the bottom.
FocusScope {
    id: layout

    required property Controls controls
    readonly property real gu: Kirigami.Units.gridUnit
    readonly property real groupGap: Math.min(gu * 2, height / 24)
    // Smaller on a short screen, where height is what runs out: below 48
    // grid units (864 pixels at the default font), all the screen can show at
    // once, every notice and every action at full size, can reach down into
    // the power actions. screenrender's "Everything at once" cases hold it.
    readonly property bool short: height < gu * 48

    objectName: "CachyOSInspired"

    ColumnLayout {
        objectName: "group"
        // Wider on a short screen, so that the notices wrap onto fewer lines.
        width: Math.min(layout.width - 2 * layout.gu, Math.max(implicitWidth, layout.gu * (layout.short ? 28 : 20)))
        x: (layout.width - width) / 2
        // Centred, but never down into the power actions along the bottom.
        y: Math.max(layout.gu, Math.min((layout.height - height) / 2, powerArea.y - height - layout.gu * 2))
        spacing: Kirigami.Units.smallSpacing

        UserName {
            controls: layout.controls
            vertical: true
            faceSize: layout.short ? layout.gu * 2.5 : layout.gu * 4
            Layout.fillWidth: true
            Layout.bottomMargin: Kirigami.Units.largeSpacing
        }
        Messages {
            controls: layout.controls
            alignment: Text.AlignHCenter
            Layout.fillWidth: true
        }
        Item {
            Layout.preferredHeight: layout.groupGap
        }
        SessionActions {
            controls: layout.controls
            alignment: Qt.AlignHCenter
            size: layout.short ? 1.5 : 1.8
            toolSize: layout.short ? 1.2 : 1.4
            toolOpacity: 0.9
            Layout.fillWidth: true
        }
        Item {
            Layout.preferredHeight: layout.groupGap
        }
        CancelRow {
            controls: layout.controls
            centred: true
            cancel.alignment: Qt.AlignHCenter
            cancel.size: 1.3
            Layout.fillWidth: true
        }
    }

    ColumnLayout {
        id: powerArea
        objectName: "group"
        anchors {
            horizontalCenter: parent.horizontalCenter
            bottom: parent.bottom
            bottomMargin: layout.gu * 1.5
        }
        spacing: Kirigami.Units.smallSpacing

        PowerRow {
            controls: layout.controls
            maximumWidth: layout.width - 2 * layout.gu
            columnSpacing: Kirigami.Units.largeSpacing
            rowSpacing: Kirigami.Units.largeSpacing
            delegate: tile
            Layout.alignment: Qt.AlignHCenter
        }
        FirmwareAction {
            controls: layout.controls
            alignment: Qt.AlignHCenter
            Layout.alignment: Qt.AlignHCenter
        }
    }

    Component {
        id: tile
        PowerTile {
            required property var modelData
            controls: layout.controls
            entry: modelData
            Layout.alignment: Qt.AlignTop
        }
    }
}
