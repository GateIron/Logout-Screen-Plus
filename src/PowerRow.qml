// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

// The power actions in a row while it fits in maximumWidth, else in two.
GridLayout {
    id: row

    required property Controls controls
    required property real maximumWidth
    property real size: 1.3
    property Component delegate: word

    readonly property var actions: controls.actions.power
    property real rowWidth: 0

    function measure(): void {
        let width = 0;
        for (let i = 0; i < repeater.count; ++i) {
            const item = repeater.itemAt(i);
            width += item ? item.implicitWidth + columnSpacing : 0;
        }
        rowWidth = width;
    }

    columns: rowWidth <= maximumWidth ? Math.max(1, actions.length) : Math.ceil(actions.length / 2)
    columnSpacing: Kirigami.Units.smallSpacing
    rowSpacing: Kirigami.Units.smallSpacing

    Repeater {
        id: repeater
        model: row.actions
        delegate: row.delegate
        onItemAdded: row.measure()
        onItemRemoved: row.measure()
    }

    Component {
        id: word
        ActionButton {
            required property var modelData
            controls: row.controls
            entry: modelData
            size: row.size
            onImplicitWidthChanged: row.measure()
        }
    }
}
