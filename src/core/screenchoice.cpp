// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#include "screenchoice.h"

#include "greeter.h"
#include "shelloverride.h"
#include "verdict.h"

#include <KConfigGroup>
#include <KPackage/Package>
#include <KPackage/PackageLoader>
#include <KSharedConfig>

#include <QFileInfo>

using namespace Qt::StringLiterals;

namespace LogoutScreenPlus
{
Choice chooseScreen(const Installation &installation)
{
    using namespace ScreenChoice;
    Choice choice;
    choice.greeter = plasmaGreeter(installation);
    const auto off = [&choice](Reason reason, const QString &detail = {}) {
        choice.reason = reason;
        choice.detail = detail;
        return choice;
    };

    if (KSharedConfig::openConfig(settingsFile)->group(usePlasmaScreenGroup).readEntry(usePlasmaScreenKey, false)) {
        return off(ChosenInSettings);
    }
    const QString sessionShell = qEnvironmentVariable("PLASMA_DEFAULT_SHELL");
    if (!sessionShell.isEmpty() && sessionShell != u"org.kde.plasma.desktop"_s) {
        return off(SessionShell, sessionShell);
    }
    if (const QString shell = shellOverride(); !shell.isEmpty()) {
        return off(ShellOverride, shell);
    }

    // The copy the greeter will load, found the way it finds it.
    const KPackage::Package package = KPackage::PackageLoader::self()->loadPackage(u"Plasma/Shell"_s, installation.packageId);
    if (!package.isValid()) {
        return off(PackageMissing);
    }
    const QString found = QFileInfo(package.path()).canonicalFilePath();
    if (found != QFileInfo(installation.installedPackage).canonicalFilePath()) {
        return off(PackageShadowed, found);
    }
    if (!QFileInfo::exists(found + u"/contents/logout/Logout.qml"_s)) {
        return off(PackageIncomplete, found);
    }

    if (choice.greeter.isEmpty()) {
        return off(NoGreeter);
    }
    const std::optional<Verdict> verdict = Verdict::read(installation.verdictDir);
    if (!verdict) {
        return off(NoVerdict);
    }
    if (!verdict->pass) {
        return off(CheckFailed, verdict->reasons.value(0));
    }
    if (verdict->version != installation.version || verdict->greeter != choice.greeter || verdict->greeterSha256.isEmpty()
        || verdict->greeterSha256 != sha256Hex(choice.greeter)) {
        return off(VerdictStale);
    }
    return choice;
}

bool startsInThisSession(const Installation &installation)
{
    return qEnvironmentVariable("XDG_DATA_DIRS").split(u':', Qt::SkipEmptyParts).contains(installation.sessionFolder);
}

QString describe(const Choice &choice)
{
    using namespace ScreenChoice;
    switch (choice.reason) {
    case InUse:
        return u"Logout Screen Plus's screen"_s;
    case ChosenInSettings:
        return u"Plasma's own screen is chosen in the settings"_s;
    case SessionShell:
        return u"the session uses the shell package %1"_s.arg(choice.detail);
    case ShellOverride:
        return u"Plasma is set to the shell package %1"_s.arg(choice.detail);
    case PackageMissing:
        return u"the shell package is not installed"_s;
    case PackageShadowed:
        return u"%1 would be used instead of the installed shell package"_s.arg(choice.detail);
    case PackageIncomplete:
        return u"the shell package at %1 is incomplete"_s.arg(choice.detail);
    case NoGreeter:
        return u"Plasma's logout greeter was not found"_s;
    case NoVerdict:
        return u"the compatibility check has recorded no verdict"_s;
    case CheckFailed:
        return u"the compatibility check failed: %1"_s.arg(choice.detail);
    case VerdictStale:
        return u"the verdict is for another greeter or version; the check has not run since"_s;
    case NotInSession:
        return u"this session started before Logout Screen Plus was installed"_s;
    }
    return {};
}
}
