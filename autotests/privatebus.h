// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QFile>
#include <QProcess>
#include <QTemporaryDir>

/*
    A bus of the test's own in place of both the system and the session bus,
    started before anything connects to either: a test must never lock this
    desktop or start a program on it. Without service directories, nothing
    a call names can be started on it and outlive the test, as a portal or a
    secrets daemon would on a bus from dbus-run-session.
*/
class PrivateBus
{
public:
    // The bus's address, or empty if it did not start.
    QByteArray start()
    {
        if (!m_dir.isValid()) {
            return {};
        }
        const QString busConfig = m_dir.filePath(QStringLiteral("bus.conf"));
        QFile config(busConfig);
        if (!config.open(QIODevice::WriteOnly)) {
            return {};
        }
        // The policy is the stock session bus's; one without its eavesdrop rules answered nothing.
        config.write("<busconfig><type>session</type><listen>unix:dir=" + QFile::encodeName(m_dir.path())
                     + "</listen><auth>EXTERNAL</auth><policy context=\"default\"><allow send_destination=\"*\" eavesdrop=\"true\"/>"
                       "<allow eavesdrop=\"true\"/><allow own=\"*\"/></policy></busconfig>\n");
        config.close();
        m_bus.start(QStringLiteral("dbus-daemon"),
                    {QStringLiteral("--config-file=") + busConfig, QStringLiteral("--nofork"), QStringLiteral("--print-address")});
        if (!m_bus.waitForReadyRead(10000)) {
            return {};
        }
        const QByteArray address = m_bus.readLine().trimmed();
        qputenv("DBUS_SYSTEM_BUS_ADDRESS", address);
        qputenv("DBUS_SESSION_BUS_ADDRESS", address);
        return address;
    }

    ~PrivateBus()
    {
        m_bus.terminate();
        m_bus.waitForFinished();
    }

private:
    QTemporaryDir m_dir;
    QProcess m_bus;
};
