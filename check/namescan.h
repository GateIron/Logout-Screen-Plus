// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QString>
#include <QStringList>

namespace LogoutScreenPlus::NameScan
{
struct Result {
    QString error; // the binary could not be read
    QStringList missing; // names from greeterinterface.h not in it
    bool ok() const
    {
        return error.isEmpty() && missing.isEmpty();
    }
};

// Looks for every name the screen takes from the greeter in the greeter's
// binary, each as the greeter stores it: context properties and map keys as
// QStringLiteral data (UTF-16LE, NUL-terminated), signal signatures as
// SIGNAL() strings ('2', the signature in UTF-8, NUL).
Result scan(const QString &greeterPath);
}
