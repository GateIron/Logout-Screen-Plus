// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

// Who is signed in: the picture and the name, side by side, or the name
// under the picture and larger, as the heading of a centred layout.
GridLayout {
    id: userName

    required property Controls controls
    property bool vertical: false
    property real faceSize: Kirigami.Units.gridUnit * 2.5

    columns: vertical ? 1 : 2
    columnSpacing: Kirigami.Units.largeSpacing
    rowSpacing: Kirigami.Units.smallSpacing

    Kirigami.Icon {
        source: userName.controls.platform.userFace.toString() !== "" ? userName.controls.platform.userFace : "user-identity"
        Layout.preferredWidth: userName.faceSize
        Layout.preferredHeight: userName.faceSize
        Layout.alignment: userName.vertical ? Qt.AlignHCenter : Qt.AlignVCenter
    }
    QQC2.Label {
        text: userName.controls.platform.userName
        color: Kirigami.Theme.textColor
        opacity: userName.vertical ? 1 : 0.8
        font.pointSize: Kirigami.Theme.defaultFont.pointSize * (userName.vertical ? 1.3 : 1.2)
        elide: Text.ElideRight
        horizontalAlignment: userName.vertical ? Text.AlignHCenter : Text.AlignLeft
        Layout.fillWidth: true
    }
}
