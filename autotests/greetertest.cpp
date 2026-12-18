// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#include "greeter.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

class GreeterTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init();
    void findsPlasmasGreeter_data();
    void findsPlasmasGreeter();

private:
    QString makeGreeter(const QString &folder, bool executable = true);

    std::unique_ptr<QTemporaryDir> m_dir;
    LogoutScreenPlus::Installation m_installation;
};

void GreeterTest::init()
{
    m_dir = std::make_unique<QTemporaryDir>();
    QVERIFY(m_dir->isValid());
    m_installation.plasmaService = m_dir->filePath(u"org.kde.LogoutPrompt.service"_s);
    m_installation.greeterFolders = {m_dir->filePath(u"first"_s), m_dir->filePath(u"second"_s)};
}

QString GreeterTest::makeGreeter(const QString &folder, bool executable)
{
    QDir().mkpath(m_dir->filePath(folder));
    QFile file(m_dir->filePath(folder + u"/ksmserver-logout-greeter"_s));
    if (!file.open(QIODevice::WriteOnly)) {
        qFatal("cannot write %s", qPrintable(file.fileName()));
    }
    file.write("#!/bin/sh\n");
    file.setPermissions(executable ? QFile::ReadOwner | QFile::ExeOwner : QFile::ReadOwner);
    return file.fileName();
}

void GreeterTest::findsPlasmasGreeter_data()
{
    QTest::addColumn<QString>("execLine"); // empty: no service file; %1 is the greeter in "named"
    QTest::addColumn<QString>("expected"); // a folder's greeter, or empty for none

    QTest::newRow("the service file's") << u"Exec=%1"_s << u"named"_s;
    QTest::newRow("a space after Exec=, arguments after it") << u"Exec= %1 --windowed"_s << u"named"_s;
    QTest::newRow("no service file: the first folder's") << QString() << u"first"_s;
    QTest::newRow("another program: the first folder's") << u"Exec=/usr/bin/env PLASMA_DEFAULT_SHELL=x %1"_s << u"first"_s;
    QTest::newRow("not executable: the first folder's") << u"Exec=%1"_s << u"first"_s;
}

void GreeterTest::findsPlasmasGreeter()
{
    QFETCH(QString, execLine);
    QFETCH(QString, expected);

    const QString named = makeGreeter(u"named"_s, QString::fromLatin1(QTest::currentDataTag()) != u"not executable: the first folder's"_s);
    makeGreeter(u"second"_s);
    const QString first = makeGreeter(u"first"_s);
    if (!execLine.isEmpty()) {
        QFile service(m_installation.plasmaService);
        QVERIFY(service.open(QIODevice::WriteOnly));
        service.write(u"[D-BUS Service]\nName=org.kde.LogoutPrompt\n%1\n"_s.arg(execLine.arg(named)).toUtf8());
    }

    QCOMPARE(LogoutScreenPlus::plasmaGreeter(m_installation), expected == u"named"_s ? named : first);

    QFile::remove(first);
    QFile::remove(m_dir->filePath(u"second/ksmserver-logout-greeter"_s));
    if (expected != u"named"_s) {
        QCOMPARE(LogoutScreenPlus::plasmaGreeter(m_installation), QString());
    }
}

QTEST_GUILESS_MAIN(GreeterTest)

#include "greetertest.moc"
