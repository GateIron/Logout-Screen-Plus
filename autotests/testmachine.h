// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "greeter.h"
#include "verdict.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>

/*
    A machine where Logout Screen Plus's screen is in use, in a folder of
    its own: Plasma's service file and greeter, the shell package installed,
    a passing verdict for that greeter, no settings, and a session whose
    XDG_DATA_DIRS starts with this package's folder. Tests change one thing
    to get each reason for Plasma's own screen.
*/
class TestMachine
{
public:
    TestMachine()
    {
        using namespace Qt::StringLiterals;
        installation = {
            .plasmaService = path(u"services/org.kde.LogoutPrompt.service"_s),
            .greeterFolders = {path(u"lib"_s)},
            .verdictDir = path(u"var/lib/logout-screen-plus"_s),
            .packageId = u"com.gateiron.logoutscreenplus"_s,
            .installedPackage = path(u"share/plasma/shells/com.gateiron.logoutscreenplus"_s),
            .sessionFolder = path(u"share/logout-screen-plus/xdg"_s),
            .version = u"0.1.0"_s,
        };
        greeter = path(u"lib/ksmserver-logout-greeter"_s);
        write(u"lib/ksmserver-logout-greeter"_s, "#!/bin/sh\n");
        QFile::setPermissions(greeter, QFile::ReadOwner | QFile::ExeOwner);
        write(u"services/org.kde.LogoutPrompt.service"_s, "[D-BUS Service]\nName=org.kde.LogoutPrompt\nExec=" + greeter.toUtf8() + '\n');
        write(u"share/plasma/shells/com.gateiron.logoutscreenplus/metadata.json"_s, metadata.toByteArray());
        write(u"share/plasma/shells/com.gateiron.logoutscreenplus/contents/logout/Logout.qml"_s, "");
        writeVerdict(true);

        QDir().mkpath(path(u"config"_s));
        QDir().mkpath(path(u"xdg"_s));
        qputenv("XDG_CONFIG_HOME", QFile::encodeName(path(u"config"_s)));
        qputenv("XDG_CONFIG_DIRS", QFile::encodeName(path(u"xdg"_s)));
        qputenv("XDG_DATA_HOME", QFile::encodeName(path(u"home"_s)));
        qputenv("XDG_DATA_DIRS", QFile::encodeName(installation.sessionFolder + u':' + path(u"share"_s)));
        qunsetenv("PLASMA_DEFAULT_SHELL");
    }

    QString path(const QString &relative) const
    {
        return m_dir.filePath(relative);
    }

    void write(const QString &relative, const QByteArray &contents) const
    {
        QDir().mkpath(QFileInfo(path(relative)).path());
        QFile file(path(relative));
        if (!file.open(QIODevice::WriteOnly) || file.write(contents) != contents.size()) {
            qFatal("cannot write %s", qPrintable(file.fileName()));
        }
    }

    // pass, and for a stale one, the greeter, its hash and the version it names
    void writeVerdict(bool pass, const QString &otherGreeter = {}, const QByteArray &otherSha256 = {}, const QString &otherVersion = {}) const
    {
        using namespace Qt::StringLiterals;
        LogoutScreenPlus::Verdict verdict;
        verdict.pass = pass;
        verdict.greeter = otherGreeter.isEmpty() ? greeter : otherGreeter;
        verdict.greeterSha256 = otherSha256.isNull() ? LogoutScreenPlus::sha256Hex(greeter) : otherSha256;
        verdict.version = otherVersion.isEmpty() ? installation.version : otherVersion;
        if (!pass) {
            verdict.reasons = {u"the greeter no longer has maysd"_s};
        }
        if (const QString error = verdict.write(installation.verdictDir); !error.isEmpty()) {
            qFatal("%s", qPrintable(error));
        }
    }

    // A shell package's metadata, valid for KPackage as the greeter finds it.
    static constexpr QByteArrayView metadata = R"({"KPackageStructure": "Plasma/Shell", "KPlugin": {"Id": "com.gateiron.logoutscreenplus"},
"X-Plasma-FallbackPackage": "org.kde.plasma.desktop"})";

    LogoutScreenPlus::Installation installation;
    QString greeter;

private:
    QTemporaryDir m_dir;
};
