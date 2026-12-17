// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

// A power action as a large icon over its word, as on Plasma's own screen.
ActionButton {
    id: tile

    readonly property real gu: Kirigami.Units.gridUnit

    implicitWidth: Math.max(gu * 6, Math.min(gu * 8, tileLabel.implicitWidth + leftPadding + rightPadding))

    contentItem: ColumnLayout {
        spacing: Kirigami.Units.smallSpacing

        Kirigami.Icon {
            source: tile.entry ? tile.entry.icon : ""
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: Kirigami.Units.iconSizes.large
            Layout.preferredHeight: Kirigami.Units.iconSizes.large
        }
        QQC2.Label {
            id: tileLabel
            text: tile.Kirigami.MnemonicData.richTextLabel
            textFormat: Text.StyledText
            color: Kirigami.Theme.textColor
            font.pointSize: Kirigami.Theme.defaultFont.pointSize * 1.1
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }
    }
}
