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

    // Chosen here; whether it is actually shown is the header's business.
    readonly property bool chosen: !kcm.settings.usePlasmaScreen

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
                return i18ndc(LSP.Translation.domain, "@info", "Plasma's own logout screen is shown, because this session uses the desktop shell “%1”.", detail);
            case LSP.ScreenChoice.ShellOverride:
                return i18ndc(LSP.Translation.domain, "@info", "Plasma's own logout screen is shown instead, because Plasma is set to use the desktop shell “%1”.", detail);
            case LSP.ScreenChoice.PackageMissing:
            case LSP.ScreenChoice.PackageIncomplete:
                return i18ndc(LSP.Translation.domain, "@info", "Plasma's own logout screen is shown, because Logout Screen Plus's screen is missing. Reinstalling the package should restore it.");
            case LSP.ScreenChoice.PackageShadowed:
                return i18ndc(LSP.Translation.domain, "@info", "Plasma's own logout screen is shown, because another copy of Logout Screen Plus's screen, in %1, would be used in place of the installed one.", detail);
            case LSP.ScreenChoice.NoGreeter:
                return i18ndc(LSP.Translation.domain, "@info", "Plasma's own logout screen is shown, because Plasma's logout greeter was not found.");
            case LSP.ScreenChoice.NoVerdict:
            case LSP.ScreenChoice.VerdictStale:
                return i18ndc(LSP.Translation.domain, "@info", "Plasma's own logout screen is shown until Logout Screen Plus has been checked against this version of Plasma. That happens when Plasma is updated, or now with “sudo logout-screen-plus-check --record”.");
            case LSP.ScreenChoice.CheckFailed:
                return i18ndc(LSP.Translation.domain, "@info %1 is the reason", "Plasma's own logout screen is shown, because Logout Screen Plus does not work with this version of Plasma: %1. It is checked again whenever Plasma is updated.", detail);
            case LSP.ScreenChoice.NotInSession:
                return i18ndc(LSP.Translation.domain, "@info", "Restart the computer to start using Logout Screen Plus.");
            default:
                return "";
            }
        }
    }

    Kirigami.FormLayout {
        QQC2.CheckBox {
            id: enableCheckBox

            objectName: "enableCheckBox"
            Kirigami.FormData.label: i18ndc(LSP.Translation.domain, "@label:checkbox", "Logout screen:")
            text: i18ndc(LSP.Translation.domain, "@option:check", "Use Logout Screen Plus")
            // Stored the other way round, as UsePlasmaScreen, so that an
            // administrator's existing locked default keeps its meaning.
            checked: !kcm.settings.usePlasmaScreen
            onToggled: kcm.settings.usePlasmaScreen = !checked
            Accessible.description: offNote.text
            KCM.SettingStateBinding {
                configObject: kcm.settings
                settingName: "usePlasmaScreen"
            }
        }
        // On the page rather than in a tooltip, which touch, the keyboard and
        // anyone not hovering never see.
        QQC2.Label {
            id: offNote

            objectName: "offNote"
            Layout.fillWidth: true
            // Under the checkbox's text, not its box.
            leftPadding: LayoutMirroring.enabled ? 0 : enableCheckBox.indicator.width + enableCheckBox.spacing
            rightPadding: LayoutMirroring.enabled ? enableCheckBox.indicator.width + enableCheckBox.spacing : 0
            text: i18ndc(LSP.Translation.domain, "@info", "Off: Plasma's default screen.")
            font: Kirigami.Theme.smallFont
            wrapMode: Text.Wrap
        }

        SettingComboBox {
            objectName: "layoutComboBox"
            Kirigami.FormData.label: i18ndc(LSP.Translation.domain, "@label:listbox", "Layout:")
            settingName: "layout"
            model: [
                { value: LSP.Layout.WindowsInspired, text: i18ndc(LSP.Translation.domain, "@item:inlistbox", "Windows Inspired") },
                { value: LSP.Layout.SideBySide, text: i18ndc(LSP.Translation.domain, "@item:inlistbox", "Side by Side") },
                { value: LSP.Layout.CachyOSInspired, text: i18ndc(LSP.Translation.domain, "@item:inlistbox", "CachyOS Inspired") }
            ]
        }

        ShowCheckBox {
            Kirigami.FormData.label: i18ndc(LSP.Translation.domain, "@label:checkbox", "Show:")
            text: i18ndc(LSP.Translation.domain, "@option:check", "Restart to UEFI firmware settings")
            settingName: "showRestartToFirmware"
        }
        ShowCheckBox {
            text: i18ndc(LSP.Translation.domain, "@option:check", "Change Password")
            settingName: "showChangePassword"
        }
        ShowCheckBox {
            text: i18ndc(LSP.Translation.domain, "@option:check", "System Monitor")
            settingName: "showSystemMonitor"
        }

        Item {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: i18ndc(LSP.Translation.domain, "@title:group", "Behavior")
        }

        SettingComboBox {
            objectName: "defaultActionComboBox"
            Kirigami.FormData.label: i18ndc(LSP.Translation.domain, "@label:listbox", "Ctrl+Alt+Del selects:")
            settingName: "defaultAction"
            model: [
                { value: LSP.DefaultAction.Lock, text: i18ndc(LSP.Translation.domain, "@item:inlistbox", "Lock") },
                { value: LSP.DefaultAction.LogOut, text: i18ndc(LSP.Translation.domain, "@item:inlistbox", "Log Out") },
                { value: LSP.DefaultAction.Sleep, text: i18ndc(LSP.Translation.domain, "@item:inlistbox", "Sleep") },
                { value: LSP.DefaultAction.Hibernate, text: i18ndc(LSP.Translation.domain, "@item:inlistbox", "Hibernate") },
                { value: LSP.DefaultAction.Restart, text: i18ndc(LSP.Translation.domain, "@item:inlistbox", "Restart") },
                { value: LSP.DefaultAction.ShutDown, text: i18ndc(LSP.Translation.domain, "@item:inlistbox", "Shut Down") }
            ]
        }

        RowLayout {
            Kirigami.FormData.label: i18ndc(LSP.Translation.domain, "@label:spinbox", "Countdown:")
            Kirigami.FormData.buddyFor: countdownSpinBox
            spacing: 0

            QQC2.SpinBox {
                id: countdownSpinBox

                Accessible.name: i18ndc(LSP.Translation.domain, "@label:spinbox", "Countdown")
                from: 0
                to: kcm.countdownMaximum
                value: kcm.settings.countdown
                // KI18n's QML types declare i18ndcp, yet qmllint does not resolve it.
                textFromValue: (value, locale) => value === 0 ? i18ndc(LSP.Translation.domain, "@item:valuesuffix no countdown", "None")
                    : i18ndcp(LSP.Translation.domain, "@item:valuesuffix", "%1 second", "%1 seconds", value) // qmllint disable unqualified
                onValueModified: kcm.settings.countdown = value
                KCM.SettingStateBinding {
                    configObject: kcm.settings
                    settingName: "countdown"
                    extraEnabledConditions: root.chosen
                }
            }
            Kirigami.ContextualHelpButton {
                toolTipText: i18ndc(LSP.Translation.domain, "@info:tooltip", "An action chosen in the application launcher (Shut Down, Restart or Log Out) runs when the countdown ends; pressing any key stops it.")
            }
        }
    }

    component ShowCheckBox: QQC2.CheckBox {
        id: showCheckBox

        required property string settingName

        checked: kcm.settings[settingName]
        onToggled: kcm.settings[settingName] = checked
        KCM.SettingStateBinding {
            configObject: kcm.settings
            settingName: showCheckBox.settingName
            extraEnabledConditions: root.chosen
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
        Component.onCompleted: selectCurrent()
        KCM.SettingStateBinding {
            configObject: kcm.settings
            settingName: settingComboBox.settingName
            extraEnabledConditions: root.chosen
        }
    }
}
