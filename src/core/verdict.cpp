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
    QByteArray text = "# Written by logout-screen-plus-check; read when choosing which logout screen to show.\n";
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

std::optional<Verdict> Verdict::read(const QString &dir)
{
    QFile file(QDir(dir).filePath(u"verdict"_s));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return std::nullopt;
    }
    Verdict verdict;
    while (!file.atEnd()) {
        const QString text = QString::fromUtf8(file.readLine());
        const QString line = text.endsWith(u'\n') ? text.chopped(1) : text;
        const qsizetype equals = line.indexOf(u'=');
        if (line.startsWith(u'#') || equals < 1) {
            continue;
        }
        const QStringView key = QStringView(line).left(equals);
        const QString value = line.mid(equals + 1);
        if (key == u"result") {
            verdict.pass = value == u"pass";
        } else if (key == u"greeter") {
            verdict.greeter = value;
        } else if (key == u"greeter_sha256") {
            verdict.greeterSha256 = value.toLatin1();
        } else if (key == u"version") {
            verdict.version = value;
        } else if (key == u"checked") {
            verdict.checked = QDateTime::fromString(value, Qt::ISODate);
        } else if (key == u"reason") {
            verdict.reasons << value;
        }
    }
    return verdict;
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
