// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

// The session's actions, then the tools a little apart, one under the
// other, as every layout shows them.
ColumnLayout {
    id: column

    required property Controls controls
    property int alignment: Qt.AlignLeft
    property int iconSize: 0
    property real size: 1.8 // times the default font size
    property real toolSize: size
    property real toolOpacity: 1

    spacing: Kirigami.Units.smallSpacing

    Repeater {
        model: column.controls.actions.session
        ActionButton {
            required property var modelData
            controls: column.controls
            entry: modelData
            alignment: column.alignment
            iconSize: column.iconSize
            size: column.size
            Layout.fillWidth: true
        }
    }
    Item {
        Layout.preferredHeight: Kirigami.Units.largeSpacing
        visible: column.controls.actions.tools.length > 0
    }
    Repeater {
        model: column.controls.actions.tools
        ActionButton {
            required property var modelData
            controls: column.controls
            entry: modelData
            alignment: column.alignment
            iconSize: column.iconSize
            size: column.toolSize
            textOpacity: column.toolOpacity
            Layout.fillWidth: true
        }
    }
}
