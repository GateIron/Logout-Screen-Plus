// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Window
import org.kde.kirigami as Kirigami

// One monitor's logout screen: Plasma's dimmed background and, on the
// monitor in use, the controls. An adapter for a kind of greeter derives
// from it and supplies the greeter.
Item {
    id: root

    required property Greeter greeter
    // The layout setting, unless whoever loads the screen chooses one.
    property int layout: settings.layout
    // What the screen needs from the machine; the screen's tests replace it.
    property var platform: null

    readonly property Settings settings: Settings {}

    // The controls come to this screen, with its greeter and settings, and
    // are made the first time.
    function takeControls(): void {
        ControlsOwner.show(root, {
            greeter: root.greeter,
            settings: root.settings,
            layout: root.layout,
            platform: root.platform
        });
    }

    // In Arabic, Hebrew and the other right-to-left languages, the screen
    // reads from the right, as Plasma's does: every anchor, layout and
    // alignment below flips with it.
    LayoutMirroring.enabled: Application.layoutDirection === Qt.RightToLeft
    LayoutMirroring.childrenInherit: true

    Kirigami.Theme.inherit: false
    Kirigami.Theme.colorSet: Kirigami.Theme.Complementary

    Accessible.role: Accessible.Dialog
    Accessible.name: i18nd(Translation.domain, "Lock, switch user, log out, restart or shut down")

    Component.onCompleted: {
        ControlsOwner.join(root);
        if (!ControlsOwner.controls) {
            takeControls();
        }
    }
    // While this screen's greeter is still there: the controls move to
    // another screen now (a monitor unplugged), or go with the last.
    Component.onDestruction: (ControlsOwner.leave(root) as LogoutScreen)?.takeControls()

    // As on Plasma's own screen, the pointer brings the keyboard and the
    // controls with it. Not a MouseArea: hovering a button would take the
    // pointer from it and the controls would flicker between screens.
    HoverHandler {
        onHoveredChanged: {
            if (hovered) {
                root.Window.window?.requestActivate();
                root.takeControls();
            }
        }
    }
    Connections {
        target: root.Window.window

        function onActiveChanged(): void {
            if (root.Window.window.active) {
                root.takeControls();
            }
        }
    }

    // On every screen, with or without the controls.
    Shortcut {
        sequence: "Escape"
        onActivated: root.greeter.cancel()
    }

    // Plasma's own choice for this screen, legible under any colour scheme.
    Rectangle {
        anchors.fill: parent
        color: "black"
        opacity: 0.85
    }
    MouseArea {
        anchors.fill: parent
        onClicked: root.greeter.cancel()
    }
}
