// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#include "settings.h"
#include "defaultaction.h"

#include <QFile>
#include <QSignalSpy>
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
    void personalValueOverridesMachineDefault();
    void lockedKeyCannotBeChanged();
    void lockedGroupCannotBeChanged();
    void hiddenDefaultActionFallsBack();
    void effectiveDefaultActionFollowsSettings();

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
    QCOMPARE(settings.defaultAction(), LogoutScreenPlus::DefaultAction::LockOrSwitchUser);
    QCOMPARE(settings.layout(), LogoutScreenPlus::Layout::SideBySide);
    QCOMPARE(settings.countdown(), 30u);
    QCOMPARE(settings.showLockOrSwitchUser(), true);
    QCOMPARE(settings.showLogOut(), true);
    QCOMPARE(settings.showSleep(), true);
    QCOMPARE(settings.showHibernate(), true);
    QCOMPARE(settings.showRestart(), true);
    QCOMPARE(settings.showShutDown(), true);
    QCOMPARE(settings.showRestartToFirmware(), true);
    QCOMPARE(settings.showChangePassword(), false);
    QCOMPARE(settings.showSystemMonitor(), false);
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

void SettingsTest::hiddenDefaultActionFallsBack()
{
    writePersonal("[General]\nDefaultAction=ShutDown\n");
    Settings settings;
    QCOMPARE(LogoutScreenPlus::effectiveDefaultAction(settings), LogoutScreenPlus::DefaultAction::ShutDown);

    settings.setShowShutDown(false);
    QCOMPARE(LogoutScreenPlus::effectiveDefaultAction(settings), LogoutScreenPlus::DefaultAction::LockOrSwitchUser);

    settings.setShowLockOrSwitchUser(false);
    settings.setShowLogOut(false);
    QCOMPARE(LogoutScreenPlus::effectiveDefaultAction(settings), LogoutScreenPlus::DefaultAction::Sleep);

    settings.setShowSleep(false);
    settings.setShowHibernate(false);
    settings.setShowRestart(false);
    QCOMPARE(LogoutScreenPlus::effectiveDefaultAction(settings), LogoutScreenPlus::DefaultAction::ShutDown);
}

void SettingsTest::effectiveDefaultActionFollowsSettings()
{
    Settings settings;
    LogoutScreenPlus::EffectiveDefaultAction effective;
    QSignalSpy changed(&effective, &LogoutScreenPlus::EffectiveDefaultAction::valueChanged);
    effective.setSettings(&settings);
    QCOMPARE(effective.value(), LogoutScreenPlus::DefaultAction::LockOrSwitchUser);

    settings.setDefaultAction(LogoutScreenPlus::DefaultAction::Hibernate);
    QCOMPARE(effective.value(), LogoutScreenPlus::DefaultAction::Hibernate);
    settings.setShowHibernate(false);
    QCOMPARE(effective.value(), LogoutScreenPlus::DefaultAction::LockOrSwitchUser);
    QCOMPARE(changed.count(), 2);
}

QTEST_GUILESS_MAIN(SettingsTest)

#include "settingstest.moc"
