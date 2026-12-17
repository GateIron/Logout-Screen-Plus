// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "enums.h"

#include <QList>
#include <QVariantMap>

namespace LogoutScreenPlus::ScreenLoad
{
// The screen once in each layout, whichever the person has chosen: the
// variants ScreenLoad::check() takes. enums.h is used as a header alone, so
// the check needs none of the screen's libraries; layoutstest keeps this
// list in step with the enum.
inline QList<QVariantMap> everyLayout()
{
    QList<QVariantMap> variants;
    for (const Layout::Type layout : {Layout::WindowsInspired, Layout::SideBySide, Layout::CachyOSInspired}) {
        variants.append({{QStringLiteral("layout"), int(layout)}});
    }
    return variants;
}
}
