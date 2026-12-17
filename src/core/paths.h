// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QString>
#include <QStringList>

namespace LogoutScreenPlus
{
// Where everything the choice of screen depends on is. installedPaths()
// (installedpaths.h) gives the installed ones; tests make their own.
struct Paths {
    QString plasmaService; // Plasma's own org.kde.LogoutPrompt.service
    QStringList greeterFolders; // where Plasma's builds put the greeter
    QString verdictDir; // where the compatibility check records its verdict
    QString packageId; // the shell package's Id
    QString installedPackage; // the shell package as this package installs it
    QString sessionFolder; // the folder environment.d puts first in XDG_DATA_DIRS
    QString version; // this Logout Screen Plus
};
}
