// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

// A control's background: a tint when hovered or pressed, and when it has
// the focus, a ring in the text colour, as Windows draws its focus.
Rectangle {
    required property QQC2.AbstractButton control
    // A resting tint and edge, for a control that looks like a button.
    property bool framed: false

    radius: Kirigami.Units.cornerRadius
    color: Qt.alpha(Kirigami.Theme.textColor, control.down ? 0.28 : control.activeFocus ? 0.2 : control.hovered || framed ? 0.12 : 0)
    border.width: control.activeFocus ? 2 : framed ? 1 : 0
    border.color: Qt.alpha(Kirigami.Theme.textColor, control.activeFocus ? 1 : 0.3)
}
