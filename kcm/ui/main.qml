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
    header: Kirigami.InlineMessage {
        position: Kirigami.InlineMessage.Position.Header
        type: Kirigami.MessageType.Information
        visible: kcm.shellOverride.length > 0
        text: i18nc("@info", "Plasma's own logout screen is shown instead, because Plasma is set to use the desktop shell “%1”.", kcm.shellOverride)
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
