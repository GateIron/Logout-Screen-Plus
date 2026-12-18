// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

// One group in the middle: session and tools on the left, power on the
// right, a rule between them. The two columns stack when the screen is
// too narrow for both.
FocusScope {
    id: layout

    objectName: "SideBySide"

    required property Controls controls
    readonly property real gu: Kirigami.Units.gridUnit
    readonly property real groupGap: Math.min(gu * 2, height / 24)

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(layout.width - 2 * layout.gu, implicitWidth)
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

        GridLayout {
            id: columns

            readonly property bool stacked: layout.width - 4 * layout.gu < sessionColumn.implicitWidth + powerColumn.implicitWidth + 2 * columnSpacing + 1

            columns: stacked ? 1 : 3
            columnSpacing: layout.gu * 1.5
            rowSpacing: layout.gu

            ColumnLayout {
                id: sessionColumn
                objectName: "group"
                Layout.alignment: Qt.AlignTop
                spacing: Kirigami.Units.smallSpacing

                Repeater {
                    model: layout.controls.actions.session
                    ActionButton {
                        required property var modelData
                        controls: layout.controls
                        entry: modelData
                        iconSize: Kirigami.Units.iconSizes.medium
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
                        iconSize: Kirigami.Units.iconSizes.medium
                        Layout.fillWidth: true
                    }
                }
            }
            Kirigami.Separator {
                visible: layout.controls.actions.session.length + layout.controls.actions.tools.length > 0 && (layout.controls.actions.power.length > 0 || layout.controls.actions.firmware !== null)
                Layout.fillHeight: !columns.stacked
                Layout.fillWidth: columns.stacked
            }
            ColumnLayout {
                id: powerColumn
                objectName: "group"
                Layout.alignment: Qt.AlignTop
                spacing: Kirigami.Units.smallSpacing

                Repeater {
                    model: layout.controls.actions.power
                    ActionButton {
                        required property var modelData
                        controls: layout.controls
                        entry: modelData
                        iconSize: Kirigami.Units.iconSizes.smallMedium
                        size: 1.4
                        Layout.fillWidth: true
                    }
                }
                Repeater {
                    model: layout.controls.actions.firmware ? [layout.controls.actions.firmware] : []
                    ActionButton {
                        required property var modelData
                        controls: layout.controls
                        entry: modelData
                        size: 1.0
                        textOpacity: 0.85
                        Layout.topMargin: Kirigami.Units.largeSpacing
                    }
                }
            }
        }

        Item {
            Layout.preferredHeight: layout.groupGap
        }
        CancelRow {
            controls: layout.controls
            cancel.size: 1.3
            Layout.fillWidth: true
        }
    }
}
