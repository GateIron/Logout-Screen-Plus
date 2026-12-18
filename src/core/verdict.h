// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QDateTime>
#include <QString>
#include <QStringList>

#include <optional>

/*
    The check's verdict, kept in <dir>/verdict: written by the compatibility
    check, read by the choice of screen. A '#' comment line, then one
    key=value per line, values on one line:

        result=pass             pass or fail
        greeter=/usr/lib/...    the greeter binary checked
        greeter_sha256=...      its SHA-256: the verdict holds for this build only
        version=0.1.0           the Logout Screen Plus that checked it
        checked=...             when, in UTC, ISO 8601
        reason=...              why it failed, one line each; none on a pass
*/
namespace LogoutScreenPlus
{
struct Verdict {
    bool pass = false;
    QString greeter;
    QByteArray greeterSha256; // hex
    QString version;
    QDateTime checked;
    QStringList reasons;

    QByteArray serialize() const;

    // Replaces <dir>/verdict in one step, creating dir if need be; a reader
    // sees the old verdict or the new one, never part of either. The file is
    // 0644 and the folder 0755, whatever the umask. Returns why it could not,
    // or an empty string.
    [[nodiscard]] QString write(const QString &dir) const;

    // The verdict in <dir>, or none if there is none or it cannot be read.
    // Keys it does not know are skipped.
    static std::optional<Verdict> read(const QString &dir);

    // Removes <dir>/verdict, if there is one, before a new check: a check
    // that never gets to write() then leaves no verdict, not an old pass.
    // Returns why it could not, or an empty string.
    [[nodiscard]] static QString discard(const QString &dir);
};

// SHA-256 of a file, hex; empty if it cannot be read.
QByteArray sha256Hex(const QString &path);
}
