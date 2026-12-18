// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "screenchoice.h"

#include <QtQmlIntegration/qqmlintegration.h>

// The choice's reasons, for the settings page. The namespace itself lives
// in the static library the launcher's helper links, which has no QML.
namespace LogoutScreenPlus::ScreenChoiceForeign
{
Q_NAMESPACE
QML_FOREIGN_NAMESPACE(LogoutScreenPlus::ScreenChoice)
QML_NAMED_ELEMENT(ScreenChoice)
}
