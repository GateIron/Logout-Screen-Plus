// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

// Who is signed in: the picture and the name, side by side.
RowLayout {
    id: userName

    required property Controls controls

    spacing: Kirigami.Units.largeSpacing

    Kirigami.Icon {
        source: userName.controls.platform.userFace.toString() !== "" ? userName.controls.platform.userFace : "user-identity"
        Layout.preferredWidth: Kirigami.Units.gridUnit * 2.5
        Layout.preferredHeight: Kirigami.Units.gridUnit * 2.5
    }
    QQC2.Label {
        text: userName.controls.platform.userName
        color: Kirigami.Theme.textColor
        opacity: 0.8
        font.pointSize: Kirigami.Theme.defaultFont.pointSize * 1.2
        elide: Text.ElideRight
        Layout.fillWidth: true
    }
}
