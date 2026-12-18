// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "enums.h"

#include <QByteArray>
#include <QList>

namespace LogoutScreenPlus::ScreenLoad
{
// The settings ScreenLoad::check() loads the screen with, whatever the
// person has chosen: each layout once with every optional action shown and
// once with none and no countdown, and each of the six variants with a
// different action selected at Ctrl+Alt+Del, so that a break on a path only
// some people take is found too. Choices go in as numbers, which KConfigXT
// reads as well as names: enums.h is used as a header alone, so the check
// needs none of the screen's libraries, and its names are in those.
// variantstest reads every variant through the screen's own settings.
inline QList<QByteArray> everyVariant()
{
    QList<QByteArray> variants;
    int defaultAction = DefaultAction::LockOrSwitchUser;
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
