// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Window
import org.kde.kirigami as Kirigami
import com.gateiron.logoutscreenplus as LSP

// The logout greeter shows this on every monitor and connects the signals
// below. All it hands the screen is read here, once; the rest of the screen
// is in the com.gateiron.logoutscreenplus module.
Item {
    id: root

    signal logoutRequested
    signal haltRequested
    signal haltUpdateRequested
    signal suspendRequested(int spdMethod)
    signal rebootRequested
    signal rebootRequested2(int opt)
    signal rebootUpdateRequested
    signal cancelRequested
    signal lockScreenRequested
    signal cancelSoftwareUpdateRequested

    // The layout setting, unless whoever loads the screen chooses one.
    property int layout: settings.layout
    // What the screen needs from the machine; the screen's tests replace it.
    property var platform: null

    readonly property LSP.Settings settings: LSP.Settings {}

    // The greeter's context properties, as check/greeterinterface.h lists
    // them; the compatibility check fails a greeter that lacks any.
    // qmllint disable unqualified
    readonly property QtObject greeter: QtObject {
        readonly property string request: {
            switch (sdtype) {
            case ShutdownType.ShutdownTypeDefault:
                return "choose";
            case ShutdownType.ShutdownTypeReboot:
                return "restart";
            case ShutdownType.ShutdownTypeHalt:
                return "shutdown";
            default:
                return "logout";
            }
        }
        readonly property bool mayShutDown: maysd
        readonly property bool mayLogOut: canLogout
        readonly property bool maySleep: spdMethods.SuspendState
        readonly property bool mayHibernate: spdMethods.HibernateState
        readonly property bool uefi: isUefi
        readonly property bool updatePending: softwareUpdatePending
        // Where the next restart goes, when something has set it.
        readonly property bool firmwareSetupNext: rebootToFirmwareSetup
        readonly property bool bootLoaderMenuNext: rebootToBootLoaderMenu
        readonly property string bootLoaderEntryNext: rebootToBootLoaderEntry
    }
    // qmllint enable unqualified

    Kirigami.Theme.inherit: false
    Kirigami.Theme.colorSet: Kirigami.Theme.Complementary

    Accessible.role: Accessible.Dialog
    Accessible.name: i18nd(LSP.Translation.domain, "Lock, log out, restart or shut down")

    // The controls come to this screen, or are made here when there are none
    // yet or the screen that had them has gone (a monitor unplugged).
    function takeControls(): void {
        if (!LSP.ControlsOwner.controls) {
            LSP.ControlsOwner.controls = controlsComponent.createObject(root, {
                platform: root.platform ?? platformComponent.createObject(root)
            }) as LSP.Controls;
        } else if (LSP.ControlsOwner.controls.parent !== root) {
            LSP.ControlsOwner.controls.parent = root;
        }
        LSP.ControlsOwner.controls.forceActiveFocus();
    }

    Component.onCompleted: {
        if (!LSP.ControlsOwner.controls) {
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
        onActivated: root.cancelRequested()
    }

    // Plasma's own choice for this screen, legible under any colour scheme.
    Rectangle {
        anchors.fill: parent
        color: "black"
        opacity: 0.85
    }
    MouseArea {
        anchors.fill: parent
        onClicked: root.cancelRequested()
    }

    // The screen that hosts the controls passes their requests on; the
    // greeter connects every screen, so only one may.
    Connections {
        target: LSP.ControlsOwner.controls

        function onLogoutRequested(): void {
            root.forward(root.logoutRequested);
        }
        function onHaltRequested(): void {
            root.forward(root.haltRequested);
        }
        function onHaltUpdateRequested(): void {
            root.forward(root.haltUpdateRequested);
        }
        function onSuspendRequested(spdMethod: int): void {
            root.forward(() => root.suspendRequested(spdMethod));
        }
        function onRebootRequested(): void {
            root.forward(root.rebootRequested);
        }
        function onRebootUpdateRequested(): void {
            root.forward(root.rebootUpdateRequested);
        }
        function onCancelRequested(): void {
            root.forward(root.cancelRequested);
        }
        function onLockScreenRequested(): void {
            root.forward(root.lockScreenRequested);
        }
    }

    function forward(request: var): void {
        if (LSP.ControlsOwner.controls?.parent === root) {
            request();
        }
    }

    Component {
        id: controlsComponent
        LSP.Controls {
            greeter: root.greeter
            settings: root.settings
            layout: root.layout
        }
    }
    Component {
        id: platformComponent
        LSP.Platform {}
    }
}
