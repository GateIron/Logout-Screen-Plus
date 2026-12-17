// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "logoutscreenplus_export.h"
#include "paths.h"

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

/*
    Whether the logout greeter shows this screen or Plasma's own, decided
    here only: the greeter launcher asks through logout-screen-plus-choose,
    and the settings page shows why when it is Plasma's.
*/
namespace LogoutScreenPlus
{
namespace ScreenChoice
{
Q_NAMESPACE_EXPORT(LOGOUTSCREENPLUS_EXPORT)
QML_ELEMENT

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

struct Choice {
    ScreenChoice::Reason reason = ScreenChoice::InUse;
    QString detail; // the shell, the copy found, or the check's first reason
    QString greeter; // the greeter to start, whichever screen it shows
};

// Everything but NotInSession, which a running launcher has settled.
LOGOUTSCREENPLUS_EXPORT Choice chooseScreen(const Paths &paths);

// Whether this process's session would start the greeter through this
// package's launcher: environment.d put its folder in XDG_DATA_DIRS.
LOGOUTSCREENPLUS_EXPORT bool startsInThisSession(const Paths &paths);

// A choice in a line of English, for the journal.
LOGOUTSCREENPLUS_EXPORT QString describe(const Choice &choice);
}
