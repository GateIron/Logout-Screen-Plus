// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#include "shelloverride.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

class ShellOverrideTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void cleanup();
    void noOverride();
    void fromPlasmashellrc();
    void fromPlasmarc();
    void plasmarcFirst();
    void emptyEntryIsNoOverride();
    void fromMachineConfig();

private:
    static void write(const QString &directory, const QString &name, const QByteArray &contents);

    QTemporaryDir m_machineDir;
    QTemporaryDir m_configDir;
};

void ShellOverrideTest::initTestCase()
{
    QVERIFY(m_machineDir.isValid());
    QVERIFY(m_configDir.isValid());
    qputenv("XDG_CONFIG_DIRS", QFile::encodeName(m_machineDir.path()));
    qputenv("XDG_CONFIG_HOME", QFile::encodeName(m_configDir.path()));
}

void ShellOverrideTest::cleanup()
{
    for (const QTemporaryDir *directory : {&m_machineDir, &m_configDir}) {
        QFile::remove(directory->filePath(u"plasmarc"_s));
        QFile::remove(directory->filePath(u"plasmashellrc"_s));
    }
}

void ShellOverrideTest::write(const QString &directory, const QString &name, const QByteArray &contents)
{
    QFile file(QDir(directory).filePath(name));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(contents);
}

void ShellOverrideTest::noOverride()
{
    QCOMPARE(LogoutScreenPlus::shellOverride(), QString());
}

void ShellOverrideTest::fromPlasmashellrc()
{
    write(m_configDir.path(), u"plasmashellrc"_s, "[Shell]\nShellPackage=org.kde.plasma.mobileshell\n");
    QCOMPARE(LogoutScreenPlus::shellOverride(), u"org.kde.plasma.mobileshell"_s);
}

void ShellOverrideTest::fromPlasmarc()
{
    write(m_configDir.path(), u"plasmarc"_s, "[Shell]\nShellPackage=org.kde.plasma.bigscreen\n");
    QCOMPARE(LogoutScreenPlus::shellOverride(), u"org.kde.plasma.bigscreen"_s);
}

void ShellOverrideTest::plasmarcFirst()
{
    write(m_configDir.path(), u"plasmarc"_s, "[Shell]\nShellPackage=org.kde.plasma.bigscreen\n");
    write(m_configDir.path(), u"plasmashellrc"_s, "[Shell]\nShellPackage=org.kde.plasma.mobileshell\n");
    QCOMPARE(LogoutScreenPlus::shellOverride(), u"org.kde.plasma.bigscreen"_s);
}

void ShellOverrideTest::emptyEntryIsNoOverride()
{
    write(m_configDir.path(), u"plasmarc"_s, "[Shell]\nShellPackage=\n");
    QCOMPARE(LogoutScreenPlus::shellOverride(), QString());
}

void ShellOverrideTest::fromMachineConfig()
{
    write(m_machineDir.path(), u"plasmashellrc"_s, "[Shell]\nShellPackage=org.kde.plasma.mobileshell\n");
    QCOMPARE(LogoutScreenPlus::shellOverride(), u"org.kde.plasma.mobileshell"_s);
}

QTEST_GUILESS_MAIN(ShellOverrideTest)

#include "shelloverridetest.moc"
