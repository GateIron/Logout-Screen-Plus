// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "enums.h"
#include "logoutscreenplus_export.h"

#include <QObject>
#include <QPointer>
#include <QtQmlIntegration/qqmlintegration.h>

namespace LogoutScreenPlus
{
class Settings;

/// The action Ctrl+Alt+Del selects: the saved one, or when that is hidden, Lock or Switch User, or when that is
/// hidden too, the first of the others that is shown. With none shown, the saved one.
LOGOUTSCREENPLUS_EXPORT DefaultAction::Type effectiveDefaultAction(const Settings &settings);

/// effectiveDefaultAction() for QML, kept current as the settings change.
class LOGOUTSCREENPLUS_EXPORT EffectiveDefaultAction : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_MOC_INCLUDE("settings.h")
    Q_PROPERTY(LogoutScreenPlus::Settings *settings READ settings WRITE setSettings NOTIFY settingsChanged REQUIRED)
    Q_PROPERTY(LogoutScreenPlus::DefaultAction::Type value READ value NOTIFY valueChanged)

public:
    using QObject::QObject;

    Settings *settings() const;
    void setSettings(Settings *settings);
    DefaultAction::Type value() const;

Q_SIGNALS:
    void settingsChanged();
    void valueChanged();

private:
    void update();

    QPointer<Settings> m_settings;
    DefaultAction::Type m_value = DefaultAction::LockOrSwitchUser;
};
}
