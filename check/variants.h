// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "enums.h"

#include <QByteArray>
#include <QList>

namespace LogoutScreenPlus::ScreenLoad
{
// The settings ScreenLoad::check() loads the screen with, whatever the person
// has chosen: each layout once with every optional action shown and once with
// none and no countdown, each with a different action selected at
// Ctrl+Alt+Del, to find a break on a path only some people take. Choices go in
// as numbers, which KConfigXT reads as well as names: the names are in the
// screen's libraries, which the check does without.
inline QList<QByteArray> everyVariant()
{
    QList<QByteArray> variants;
    int defaultAction = DefaultAction::Lock;
    for (const Layout::Type layout : {Layout::WindowsInspired, Layout::SideBySide, Layout::CachyOSInspired}) {
        for (const bool everything : {true, false}) {
            const QByteArray shown = everything ? "true" : "false";
            variants.append("[General]\nLayout=" + QByteArray::number(int(layout)) //
                            + "\nDefaultAction=" + QByteArray::number(defaultAction++) //
                            + (everything ? "" : "\nCountdown=0") //
                            + "\n[Actions]\nShowRestartToFirmware=" + shown //
                            + "\nShowChangePassword=" + shown //
                            + "\nShowSystemMonitor=" + shown + '\n');
        }
    }
    return variants;
}
}
