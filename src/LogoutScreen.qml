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

    Kirigami.Theme.inherit: false
    Kirigami.Theme.colorSet: Kirigami.Theme.Complementary

    Accessible.role: Accessible.Dialog
    Accessible.name: i18nd(Translation.domain, "Lock, log out, restart or shut down")

    // The controls come to this screen, or are made here when there are none
    // yet or the screen that had them has gone (a monitor unplugged).
    function takeControls(): void {
        if (!ControlsOwner.controls) {
            ControlsOwner.controls = controlsComponent.createObject(root, {
                platform: root.platform ?? platformComponent.createObject(root)
            }) as Controls;
        } else if (ControlsOwner.controls.parent !== root) {
            ControlsOwner.controls.parent = root;
        }
        ControlsOwner.controls.forceActiveFocus();
    }

    Component.onCompleted: {
        if (!ControlsOwner.controls) {
            takeControls();
        }
    }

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

    Component {
        id: controlsComponent
        Controls {
            greeter: root.greeter
            settings: root.settings
            layout: root.layout
        }
    }
    Component {
        id: platformComponent
        Platform {}
    }
}
