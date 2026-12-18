// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "installation.h"

#include <QObject>

/*
    Whether the logout greeter shows this screen or Plasma's own, decided
    here only: the greeter launcher asks through its helper, choose,
    and the settings page shows why when it is Plasma's.
*/
namespace LogoutScreenPlus
{
// QML has it as ScreenChoice from the screen's module, by screenchoiceforeign.h.
namespace ScreenChoice
{
Q_NAMESPACE

// In the order they are tested.
enum Reason {
    InUse,
    ChosenInSettings, // UsePlasmaScreen
    SessionShell, // the session sets PLASMA_DEFAULT_SHELL to another shell
    ShellOverride, // [Shell] ShellPackage, which the greeter takes over PLASMA_DEFAULT_SHELL
    PackageMissing, // no valid copy where the greeter looks
    PackageShadowed, // another copy comes first, one the check did not examine
    PackageIncomplete, // no contents/logout/Logout.qml
    NoGreeter, // Plasma's greeter is not where Plasma's service file or builds put it
    NoVerdict, // the check has not recorded one
    CheckFailed,
    VerdictStale, // for another greeter, build of it, or version of this
    NotInSession, // settings page only: this session started before the screen was installed
};
Q_ENUM_NS(Reason)
}

// Where the settings page keeps "Use Logout Screen Plus" off, as
// logoutscreenplus.kcfg names it: the choice reads it without the
// settings' generated class, which comes with the screen's library.
// settingstest holds the two to the same key.
inline constexpr QLatin1StringView settingsFile{"logoutscreenplusrc"};
inline constexpr QLatin1StringView usePlasmaScreenGroup{"General"};
inline constexpr QLatin1StringView usePlasmaScreenKey{"UsePlasmaScreen"};

struct Choice {
    ScreenChoice::Reason reason = ScreenChoice::InUse;
    QString detail; // the shell, the copy found, or the check's first reason
    QString greeter; // the greeter to start, whichever screen it shows
};

// Everything but NotInSession, which a running launcher has settled.
Choice chooseScreen(const Installation &installation);

// Whether this process's session would start the greeter through this
// package's launcher: environment.d put its folder in XDG_DATA_DIRS.
bool startsInThisSession(const Installation &installation);

// A choice in a line of English, for the journal.
QString describe(const Choice &choice);
}
