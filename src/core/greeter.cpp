// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#include "greeter.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>

using namespace Qt::StringLiterals;

namespace LogoutScreenPlus
{
static bool isGreeter(const QString &program)
{
    const QFileInfo info(program);
    return info.fileName() == u"ksmserver-logout-greeter"_s && info.isExecutable() && info.isFile();
}

QString plasmaGreeter(const Installation &installation)
{
    QFile service(installation.plasmaService);
    if (service.open(QIODevice::ReadOnly | QIODevice::Text)) {
        while (!service.atEnd()) {
            const QString line = QString::fromUtf8(service.readLine()).trimmed();
            if (line.startsWith(u"Exec="_s)) {
                const QString program = line.mid(5).section(u' ', 0, 0, QString::SectionSkipEmpty);
                if (isGreeter(program)) {
                    return program;
                }
                break;
            }
        }
    }
    for (const QString &folder : installation.greeterFolders) {
        const QString program = QDir(folder).filePath(u"ksmserver-logout-greeter"_s);
        if (isGreeter(program)) {
            return program;
        }
    }
    return {};
}
}
