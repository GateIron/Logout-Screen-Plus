// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#include "namescan.h"
#include "greeterinterface.h"

#include <QByteArrayView>
#include <QFile>
#include <QStringEncoder>

namespace LogoutScreenPlus::NameScan
{
namespace GI = GreeterInterface;

// How the greeter stores each kind of name, terminator included: without
// it, "ShutdownType" would be found inside "ShutdownTypeDefault".

// QStringLiteral: UTF-16LE and a 16-bit NUL.
static QByteArray stringLiteral(std::string_view name)
{
    QStringEncoder toUtf16le(QStringEncoder::Utf16LE);
    return QByteArray(toUtf16le(QString::fromUtf8(name.data(), qsizetype(name.size())))) + QByteArray(2, '\0');
}

// SIGNAL(): '2', the signature, and a NUL.
static QByteArray signalMacro(std::string_view signature)
{
    return '2' + QByteArray(signature.data(), qsizetype(signature.size())) + '\0';
}

Result scan(const QString &greeterPath)
{
    Result result;
    QFile file(greeterPath);
    if (!file.open(QIODevice::ReadOnly)) {
        result.error = file.errorString();
        return result;
    }
    const uchar *data = file.map(0, file.size());
    if (!data) {
        result.error = file.errorString();
        return result;
    }
    const QByteArrayView binary(data, file.size());

    const auto check = [&](std::string_view name, const QByteArray &needle) {
        if (!binary.contains(needle)) {
            result.missing << QString::fromUtf8(name.data(), qsizetype(name.size()));
        }
    };
    // Only the form the greeter stores a kind of name in counts: "canLogout"
    // is also in the binary as UTF-8, as SessionManagement's method, and
    // would pass a scan that took either encoding after the context property
    // had gone.
    for (const GI::Context::ContextProperty &property : GI::Context::contextProperties) {
        check(property.name, stringLiteral(property.name));
    }
    for (const GI::Context::MapKey &key : GI::Context::mapKeys) {
        check(key.key, stringLiteral(key.key));
    }
    for (std::string_view signature : GI::Context::signalSignatures) {
        check(signature, signalMacro(signature));
    }
    return result;
}
}
