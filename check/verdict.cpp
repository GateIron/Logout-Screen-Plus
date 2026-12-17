// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#include "verdict.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QSaveFile>

using namespace Qt::StringLiterals;

namespace LogoutScreenPlus
{
static QByteArray line(QByteArrayView key, const QString &value)
{
    QString single = value;
    single.replace(u'\n', u' ').replace(u'\r', u' ');
    return key.toByteArray() + '=' + single.toUtf8() + '\n';
}

QByteArray Verdict::serialize() const
{
    QByteArray text = "# Written by logout-screen-plus-check; read by the Logout Screen Plus greeter launcher.\n";
    text += line("result", pass ? u"pass"_s : u"fail"_s);
    text += line("greeter", greeter);
    text += line("greeter_sha256", QString::fromLatin1(greeterSha256));
    text += line("version", version);
    text += line("checked", checked.toUTC().toString(Qt::ISODate));
    for (const QString &reason : reasons) {
        text += line("reason", reason);
    }
    return text;
}

bool Verdict::discard(const QString &dir, QString *error)
{
    QFile file(QDir(dir).filePath(u"verdict"_s));
    if (!file.exists() || file.remove()) {
        return true;
    }
    *error = file.errorString();
    return false;
}

bool Verdict::write(const QString &dir, QString *error) const
{
    // The launcher reads it as whoever is signed in, whatever umask the
    // caller had.
    constexpr auto readable = QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ReadGroup | QFileDevice::ReadOther;
    constexpr auto searchable = readable | QFileDevice::ExeOwner | QFileDevice::ExeGroup | QFileDevice::ExeOther;
    if (!QDir().mkpath(dir) || !QFile::setPermissions(dir, searchable)) {
        *error = u"cannot create %1"_s.arg(dir);
        return false;
    }
    QSaveFile file(dir + u"/verdict"_s);
    if (!file.open(QIODevice::WriteOnly) || !file.setPermissions(readable) || file.write(serialize()) < 0 || !file.commit()) {
        *error = file.errorString();
        return false;
    }
    return true;
}

QByteArray sha256Hex(const QString &path)
{
    QFile file(path);
    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (!file.open(QIODevice::ReadOnly) || !hash.addData(&file)) {
        return {};
    }
    return hash.result().toHex();
}
}
