// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "logoutscreenplus_export.h"

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

namespace LogoutScreenPlus
{
namespace DefaultAction
{
Q_NAMESPACE_EXPORT(LOGOUTSCREENPLUS_EXPORT)
QML_ELEMENT

enum Type {
    LockOrSwitchUser,
    LogOut,
    Sleep,
    Hibernate,
    Restart,
    ShutDown,
};
Q_ENUM_NS(Type)
}

namespace Layout
{
Q_NAMESPACE_EXPORT(LOGOUTSCREENPLUS_EXPORT)
QML_ELEMENT

enum Type {
    WindowsInspired,
    SideBySide,
    CachyOSInspired,
};
Q_ENUM_NS(Type)
}
}
