// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

// For the greeter launcher: prints the greeter to start, then "use" if it
// should show this screen, or why it should show Plasma's own.

#include "installedpaths.h"
#include "screenchoice.h"

#include <QCoreApplication>
#include <QTextStream>

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    const LogoutScreenPlus::Choice choice = LogoutScreenPlus::chooseScreen(LogoutScreenPlus::installedPaths());
    QTextStream out(stdout);
    out << choice.greeter << '\n' << (choice.reason == LogoutScreenPlus::ScreenChoice::InUse ? QStringLiteral("use") : describe(choice)) << '\n';
    return 0;
}
