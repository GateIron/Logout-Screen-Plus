// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

pragma Singleton

import QtQuick

// The greeter shows one screen per monitor, all from one engine. The
// controls exist once and move to the screen under the pointer, as on
// Plasma's own screen; every other screen is only dimmed.
QtObject {
    property Controls controls: null
}
