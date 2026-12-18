// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QByteArray>
#include <QList>
#include <QStringList>

#include <chrono>

namespace LogoutScreenPlus::ScreenLoad
{
/*
    Loads the logout screen of a Plasma/Shell package (an installed id or a
    folder) offscreen, in this process, the way the greeter does, against the
    fake greeter in each of FakeGreeter::statesToCheck(). Returns every
    problem found; none means it loads cleanly.

    Any QML warning or error fails it, runtime ones included: the greeter
    falls back to Plasma's screen only when the file fails to compile, so a
    binding that breaks at run time would leave a broken screen. Needs a
    QGuiApplication on the offscreen platform.

    Each variant is the text of the screen's settings file,
    logoutscreenplusrc; the screen is loaded once per variant in every
    state. It reads its settings from a folder made for the call and from
    nowhere else, so neither the caller's own nor an administrator's
    defaults in XDG_CONFIG_DIRS change what is loaded. For the call,
    XDG_CONFIG_HOME and XDG_CONFIG_DIRS point there; nothing in the process
    may have opened logoutscreenplusrc before.
*/
QStringList check(const QString &package, const QList<QByteArray> &variants = {QByteArray()});

// The longest one load may wait before check() gives up on it, and with it on
// the rest: for a caller that sets a limit of its own on the whole.
std::chrono::seconds longestLoad();
}
