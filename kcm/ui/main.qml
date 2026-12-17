// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kcmutils as KCM
import org.kde.kirigami as Kirigami
import com.gateiron.logoutscreenplus as LSP

KCM.SimpleKCM {
    id: root

    readonly property bool inUse: !kcm.settings.usePlasmaScreen

    headerPaddingEnabled: false
    // Why Plasma's own screen shows instead, unless chosen here.
    header: Kirigami.InlineMessage {
        objectName: "screenMessage"
        readonly property int reason: kcm.screenStatus.reason
        readonly property string detail: kcm.screenStatus.detail
        position: Kirigami.InlineMessage.Position.Header
        type: reason === LSP.ScreenChoice.CheckFailed || reason === LSP.ScreenChoice.NoGreeter ? Kirigami.MessageType.Warning : Kirigami.MessageType.Information
        visible: text.length > 0
        text: {
            switch (reason) {
            case LSP.ScreenChoice.SessionShell:
                return i18nc("@info", "Plasma's own logout screen is shown, because this session uses the desktop shell “%1”.", detail);
            case LSP.ScreenChoice.ShellOverride:
                return i18nc("@info", "Plasma's own logout screen is shown instead, because Plasma is set to use the desktop shell “%1”.", detail);
            case LSP.ScreenChoice.PackageMissing:
            case LSP.ScreenChoice.PackageIncomplete:
                return i18nc("@info", "Plasma's own logout screen is shown, because Logout Screen Plus's screen is missing. Reinstalling the package should restore it.");
            case LSP.ScreenChoice.PackageShadowed:
                return i18nc("@info", "Plasma's own logout screen is shown, because another copy of Logout Screen Plus's screen, in %1, would be used in place of the installed one.", detail);
            case LSP.ScreenChoice.NoGreeter:
                return i18nc("@info", "Plasma's own logout screen is shown, because Plasma's logout greeter was not found.");
            case LSP.ScreenChoice.NoVerdict:
            case LSP.ScreenChoice.VerdictStale:
                return i18nc("@info", "Plasma's own logout screen is shown until Logout Screen Plus has been checked against this version of Plasma. That happens when Plasma is updated, or now with “sudo logout-screen-plus-check --record”.");
            case LSP.ScreenChoice.CheckFailed:
                return i18nc("@info %1 is the reason", "Plasma's own logout screen is shown, because Logout Screen Plus does not work with this version of Plasma: %1. It is checked again whenever Plasma is updated.", detail);
            case LSP.ScreenChoice.NotInSession:
                return i18nc("@info", "Log out and back in to start using Logout Screen Plus.");
            default:
                return "";
            }
        }
    }

    Kirigami.FormLayout {
        QQC2.CheckBox {
            Kirigami.FormData.label: i18nc("@label", "Logout screen:")
            text: i18nc("@option:check", "Use Plasma's own logout screen")
            checked: kcm.settings.usePlasmaScreen
            onToggled: kcm.settings.usePlasmaScreen = checked
            KCM.SettingStateBinding {
                configObject: kcm.settings
                settingName: "usePlasmaScreen"
            }
        }

        SettingComboBox {
            objectName: "layoutComboBox"
            Kirigami.FormData.label: i18nc("@label:listbox", "Layout:")
            settingName: "layout"
            model: [
                { value: LSP.Layout.WindowsInspired, text: i18nc("@item:inlistbox", "Windows Inspired") },
                { value: LSP.Layout.SideBySide, text: i18nc("@item:inlistbox", "Side by Side") },
                { value: LSP.Layout.CachyOSInspired, text: i18nc("@item:inlistbox", "CachyOS Inspired") }
            ]
        }

        Item {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: i18nc("@title:group", "Actions")
        }

        ActionCheckBox {
            Kirigami.FormData.label: i18nc("@label", "Session:")
            text: i18nc("@option:check", "Lock or Switch User")
            settingName: "showLockOrSwitchUser"
        }
        ActionCheckBox {
            text: i18nc("@option:check", "Log Out")
            settingName: "showLogOut"
        }
        ActionCheckBox {
            Kirigami.FormData.label: i18nc("@label", "Power:")
            text: i18nc("@option:check", "Sleep")
            settingName: "showSleep"
        }
        ActionCheckBox {
            text: i18nc("@option:check", "Hibernate")
            settingName: "showHibernate"
        }
        ActionCheckBox {
            text: i18nc("@option:check", "Restart")
            settingName: "showRestart"
        }
        ActionCheckBox {
            text: i18nc("@option:check", "Shut Down")
            settingName: "showShutDown"
        }
        ActionCheckBox {
            Kirigami.FormData.label: i18nc("@label", "Tools:")
            text: i18nc("@option:check", "Restart to UEFI firmware settings")
            settingName: "showRestartToFirmware"
        }
        ActionCheckBox {
            Kirigami.FormData.label: i18nc("@label", "Windows comfort:")
            text: i18nc("@option:check", "Change Password")
            settingName: "showChangePassword"
        }
        ActionCheckBox {
            text: i18nc("@option:check", "System Monitor")
            settingName: "showSystemMonitor"
        }

        Item {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: i18nc("@title:group", "Behavior")
        }

        SettingComboBox {
            id: defaultActionComboBox

            readonly property var allActions: [
                { value: LSP.DefaultAction.LockOrSwitchUser, text: i18nc("@item:inlistbox", "Lock or Switch User"), shown: kcm.settings.showLockOrSwitchUser },
                { value: LSP.DefaultAction.LogOut, text: i18nc("@item:inlistbox", "Log Out"), shown: kcm.settings.showLogOut },
                { value: LSP.DefaultAction.Sleep, text: i18nc("@item:inlistbox", "Sleep"), shown: kcm.settings.showSleep },
                { value: LSP.DefaultAction.Hibernate, text: i18nc("@item:inlistbox", "Hibernate"), shown: kcm.settings.showHibernate },
                { value: LSP.DefaultAction.Restart, text: i18nc("@item:inlistbox", "Restart"), shown: kcm.settings.showRestart },
                { value: LSP.DefaultAction.ShutDown, text: i18nc("@item:inlistbox", "Shut Down"), shown: kcm.settings.showShutDown }
            ]

            function textOf(value: int): string {
                return allActions.find(action => action.value === value)?.text ?? "";
            }

            objectName: "defaultActionComboBox"
            Kirigami.FormData.label: i18nc("@label:listbox", "Ctrl+Alt+Del selects:")
            settingName: "defaultAction"
            model: allActions.filter(action => action.shown || action.value === kcm.settings.defaultAction)
        }

        QQC2.Label {
            objectName: "defaultActionHint"
            Layout.maximumWidth: Kirigami.Units.gridUnit * 20
            visible: root.inUse && effectiveDefaultAction.value !== kcm.settings.defaultAction
            text: i18nc("@info %1 is an action such as Log Out", "That action is hidden, so Ctrl+Alt+Del selects %1 instead, or the first action this computer offers.", defaultActionComboBox.textOf(effectiveDefaultAction.value))
            wrapMode: Text.Wrap
            font: Kirigami.Theme.smallFont

            LSP.EffectiveDefaultAction {
                id: effectiveDefaultAction
                settings: kcm.settings
            }
        }

        RowLayout {
            Kirigami.FormData.label: i18nc("@label:spinbox", "Countdown:")
            Kirigami.FormData.buddyFor: countdownSpinBox
            spacing: 0

            QQC2.SpinBox {
                id: countdownSpinBox

                Accessible.name: i18nc("@label:spinbox", "Countdown")
                from: 0
                to: kcm.countdownMaximum
                value: kcm.settings.countdown
                textFromValue: (value, locale) => value === 0 ? i18nc("@item:valuesuffix no countdown", "None") : i18ncp("@item:valuesuffix", "%1 second", "%1 seconds", value)
                onValueModified: kcm.settings.countdown = value
                KCM.SettingStateBinding {
                    configObject: kcm.settings
                    settingName: "countdown"
                    extraEnabledConditions: root.inUse
                }
            }
            Kirigami.ContextualHelpButton {
                toolTipText: i18nc("@info:tooltip", "An action chosen in the application launcher (Shut Down, Restart or Log Out) runs when the countdown ends; pressing any key stops it.")
            }
        }
    }

    component ActionCheckBox: QQC2.CheckBox {
        id: actionCheckBox

        required property string settingName

        checked: kcm.settings[settingName]
        onToggled: kcm.settings[settingName] = checked
        KCM.SettingStateBinding {
            configObject: kcm.settings
            settingName: actionCheckBox.settingName
            extraEnabledConditions: root.inUse
        }
    }

    component SettingComboBox: QQC2.ComboBox {
        id: settingComboBox

        required property string settingName

        readonly property var settingValue: kcm.settings[settingName]

        function selectCurrent(): void {
            currentIndex = indexOfValue(settingValue);
        }

        implicitContentWidthPolicy: QQC2.ComboBox.WidestText
        textRole: "text"
        valueRole: "value"
        onActivated: kcm.settings[settingName] = currentValue
        onSettingValueChanged: selectCurrent()
        onModelChanged: selectCurrent()
        Component.onCompleted: selectCurrent()
        KCM.SettingStateBinding {
            configObject: kcm.settings
            settingName: settingComboBox.settingName
            extraEnabledConditions: root.inUse
        }
    }
}
