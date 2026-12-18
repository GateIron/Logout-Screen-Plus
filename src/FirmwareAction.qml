// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

pragma ComponentBehavior: Bound

import QtQuick

// Restart to UEFI Firmware Settings, small, where the machine offers it.
Loader {
    id: loader

    required property Controls controls
    property int alignment: Qt.AlignLeft

    active: loader.controls.actions.firmware !== null
    // Not offered, it takes no place in a layout, not even its spacing.
    visible: loader.active
    sourceComponent: ActionButton {
        controls: loader.controls
        entry: loader.controls.actions.firmware
        alignment: loader.alignment
        size: 1.0
        textOpacity: 0.85
    }
}
