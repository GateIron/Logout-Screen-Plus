// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

pragma Singleton

import QtQuick

// Where the screen's words come from: ours, and Plasma's wherever Plasma
// has the action, so they read and translate as on Plasma's own screen.
QtObject {
    readonly property string domain: "logoutscreenplus"
    readonly property string plasmaDomain: "plasma_shell_org.kde.plasma.desktop"
}
