// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#include "shelloverride.h"

#include <KConfigGroup>
#include <KSharedConfig>

using namespace Qt::StringLiterals;

namespace LogoutScreenPlus
{
QString shellOverride()
{
    // plasma-workspace !6662 moves plasmashell and global themes to plasmarc, read first; the greeter still reads plasmashellrc.
    for (const QString &file : {u"plasmarc"_s, u"plasmashellrc"_s}) {
        const QString shell = KSharedConfig::openConfig(file)->group(u"Shell"_s).readEntry("ShellPackage", QString());
        if (!shell.isEmpty()) {
            return shell;
        }
    }
    return {};
}
}
