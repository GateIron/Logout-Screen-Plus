// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#include "settings.h"
#include "screenchoice.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;
using LogoutScreenPlus::Settings;

class SettingsTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void init();
    void defaults();
    void choiceReadsTheSameKey();
    void personalValueOverridesMachineDefault();
    void lockedKeyCannotBeChanged();
    void lockedGroupCannotBeChanged();

private:
    void writeMachineDefaults(const QByteArray &contents);
    void writePersonal(const QByteArray &contents);

    QTemporaryDir m_machineDir;
    QTemporaryDir m_personalDir;
};

void SettingsTest::initTestCase()
{
    QVERIFY(m_machineDir.isValid());
    QVERIFY(m_personalDir.isValid());
    qputenv("XDG_CONFIG_DIRS", QFile::encodeName(m_machineDir.path()));
    qputenv("XDG_CONFIG_HOME", QFile::encodeName(m_personalDir.path()));
}

void SettingsTest::init()
{
    writeMachineDefaults({});
    writePersonal({});
}

void SettingsTest::writeMachineDefaults(const QByteArray &contents)
{
    QFile file(m_machineDir.filePath(u"logoutscreenplusrc"_s));
    QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
    file.write(contents);
}

void SettingsTest::writePersonal(const QByteArray &contents)
{
    QFile file(m_personalDir.filePath(u"logoutscreenplusrc"_s));
    QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
    file.write(contents);
}

void SettingsTest::defaults()
{
    const Settings settings;

    QCOMPARE(settings.usePlasmaScreen(), false);
    QCOMPARE(settings.defaultAction(), LogoutScreenPlus::DefaultAction::Lock);
    QCOMPARE(settings.layout(), LogoutScreenPlus::Layout::SideBySide);
    QCOMPARE(settings.countdown(), 30u);
    QCOMPARE(settings.showRestartToFirmware(), true);
    QCOMPARE(settings.showChangePassword(), false);
    QCOMPARE(settings.showSystemMonitor(), false);
}

// The screen's choice reads "Use Logout Screen Plus" off by itself.
void SettingsTest::choiceReadsTheSameKey()
{
    Settings settings;
    const KConfigSkeletonItem *item = settings.findItem(u"usePlasmaScreen"_s);
    QVERIFY(item);
    QCOMPARE(settings.config()->name(), LogoutScreenPlus::settingsFile);
    QCOMPARE(item->group(), LogoutScreenPlus::usePlasmaScreenGroup);
    QCOMPARE(item->key(), LogoutScreenPlus::usePlasmaScreenKey);
    QCOMPARE(item->getDefault(), QVariant(false));
}

void SettingsTest::personalValueOverridesMachineDefault()
{
    writeMachineDefaults("[General]\nCountdown=10\nDefaultAction=ShutDown\nLayout=WindowsInspired\n[Actions]\nShowSystemMonitor=true\n");
    writePersonal("[General]\nCountdown=5\nLayout=CachyOSInspired\n");

    const Settings settings;

    QCOMPARE(settings.countdown(), 5u);
    QCOMPARE(settings.layout(), LogoutScreenPlus::Layout::CachyOSInspired);
    QCOMPARE(settings.defaultAction(), LogoutScreenPlus::DefaultAction::ShutDown);
    QCOMPARE(settings.showSystemMonitor(), true);
}

void SettingsTest::lockedKeyCannotBeChanged()
{
    writeMachineDefaults("[General]\nUsePlasmaScreen[$i]=true\n");
    writePersonal("[General]\nUsePlasmaScreen=false\n");

    {
        Settings settings;
        QCOMPARE(settings.usePlasmaScreen(), true);
        QVERIFY(settings.isUsePlasmaScreenImmutable());

        settings.setUsePlasmaScreen(false);
        QCOMPARE(settings.usePlasmaScreen(), true);
        QVERIFY(settings.save());
    }

    QCOMPARE(Settings().usePlasmaScreen(), true);
}

void SettingsTest::lockedGroupCannotBeChanged()
{
    writeMachineDefaults("[Actions][$i]\nShowChangePassword=true\n");

    Settings settings;
    QVERIFY(settings.isShowChangePasswordImmutable());
    QVERIFY(settings.isShowSystemMonitorImmutable());
    QVERIFY(!settings.isCountdownImmutable());

    settings.setShowSystemMonitor(true);
    QCOMPARE(settings.showSystemMonitor(), false);
    QCOMPARE(settings.showChangePassword(), true);
}

QTEST_GUILESS_MAIN(SettingsTest)

#include "settingstest.moc"
