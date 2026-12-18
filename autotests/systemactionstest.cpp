// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#include "systemactions.h"

#include <KSharedConfig>
#include <KSycoca>
#include <QDBusConnection>
#include <QDBusContext>
#include <QDBusError>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDBusPendingCallWatcher>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QScopeGuard>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;
using LogoutScreenPlus::SystemActions;

// Stands in for logind's manager on a private bus, for the two calls
// SystemActions makes.
class Login1 : public QObject, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.login1.Manager")
    Q_PROPERTY(bool RebootToFirmwareSetup MEMBER firmwareFlag)
    Q_PROPERTY(QString RebootToBootLoaderEntry MEMBER bootLoaderEntry)

public:
    bool firmwareFlag = false;
    QString bootLoaderEntry;
    // What CanRebootToFirmwareSetup answers; empty for an error.
    QString answer = u"yes"_s;
    bool refuseSet = false;
    int queries = 0;
    QList<bool> sets;

public Q_SLOTS:
    QString CanRebootToFirmwareSetup()
    {
        ++queries;
        if (answer.isEmpty()) {
            sendErrorReply(QDBusError::AccessDenied, u"refused"_s);
        }
        return answer;
    }

    // Not logind's: answered only after every call sent before it, so a test
    // can wait for the calls an earlier test left behind.
    void Ping()
    {
    }

    void SetRebootToFirmwareSetup(bool enable)
    {
        if (refuseSet) {
            sendErrorReply(QDBusError::AccessDenied, u"refused"_s);
            return;
        }
        sets << enable;
        firmwareFlag = enable;
    }
};

class SystemActionsTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void cleanupTestCase();
    void init();
    void offersOnlyWhatIsInstalled();
    void noSettingsWhereRestricted();
    void opensSystemMonitor();
    void opensSettings();
    void reportsAFailedLaunch();
    void offersRestartToFirmware_data();
    void offersRestartToFirmware();
    void restartsToFirmware();
    void reportsARefusedFirmwareRestart();
    void offersUndo_data();
    void offersUndo();
    void undoesARestartToFirmware();
    void reportsARefusedUndo();

private:
    QTemporaryDir m_dataDir;
    QTemporaryDir m_cacheDir;
    QTemporaryDir m_busDir;
    QProcess m_bus;
    Login1 m_login1;
};

static void writeDesktopEntry(const QString &path, const QByteArray &exec)
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("[Desktop Entry]\nType=Application\nName=Stand-in\nExec=" + exec + "\n");
}

void SystemActionsTest::initTestCase()
{
    QVERIFY(m_dataDir.isValid());
    QVERIFY(m_cacheDir.isValid());
    QVERIFY(m_busDir.isValid());
    qputenv("XDG_DATA_HOME", QFile::encodeName(m_dataDir.filePath(u"home"_s)));
    qputenv("XDG_DATA_DIRS", QFile::encodeName(m_dataDir.filePath(u"system"_s)));
    qputenv("XDG_CACHE_HOME", QFile::encodeName(m_cacheDir.path()));
    qputenv("XDG_CONFIG_HOME", QFile::encodeName(m_dataDir.filePath(u"config"_s)));

    const QString applications = m_dataDir.filePath(u"system/applications"_s);
    QVERIFY(QDir().mkpath(applications));
    // Records the environment it was started with.
    const QString recorder = m_dataDir.filePath(u"record-environment"_s);
    QFile script(recorder);
    QVERIFY(script.open(QIODevice::WriteOnly));
    script.write("#!/bin/sh\nenv >\"$1.part\" && mv \"$1.part\" \"$1\"\n");
    script.close();
    QVERIFY(script.setPermissions(script.permissions() | QFileDevice::ExeOwner));
    writeDesktopEntry(applications + u"/org.kde.plasma-systemmonitor.desktop"_s,
                      QFile::encodeName(recorder) + ' ' + QFile::encodeName(m_dataDir.filePath(u"launched"_s)));
    // As on a machine with plasma-workspace but without System Settings.
    writeDesktopEntry(applications + u"/kcm_users.desktop"_s, "logout-screen-plus-no-such-program kcm_users");
    writeDesktopEntry(applications + u"/kcm_logoutscreenplus.desktop"_s, "touch " + QFile::encodeName(m_dataDir.filePath(u"settings"_s)));
    KSycoca::self()->ensureCacheValid();

    // A private bus in place of the system bus, before anything connects to it.
    m_bus.start(u"dbus-daemon"_s, {u"--session"_s, u"--nofork"_s, u"--print-address"_s, u"--address=unix:dir=%1"_s.arg(m_busDir.path())});
    QVERIFY(m_bus.waitForReadyRead(10000));
    const QByteArray address = m_bus.readLine().trimmed();
    qputenv("DBUS_SYSTEM_BUS_ADDRESS", address);

    QDBusConnection login1Bus = QDBusConnection::connectToBus(QString::fromUtf8(address), u"login1"_s);
    QVERIFY(login1Bus.isConnected());
    QVERIFY(login1Bus.registerObject(u"/org/freedesktop/login1"_s, &m_login1, QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllProperties));
    QVERIFY(login1Bus.registerService(u"org.freedesktop.login1"_s));
}

void SystemActionsTest::cleanupTestCase()
{
    QDBusConnection::disconnectFromBus(u"login1"_s);
    m_bus.terminate();
    m_bus.waitForFinished();
}

void SystemActionsTest::init()
{
    // The calls go out on the system bus connection in order, so once this
    // one is answered, logind has seen every call an earlier test made.
    const QDBusPendingCall ping = QDBusConnection::systemBus().asyncCall(
        QDBusMessage::createMethodCall(u"org.freedesktop.login1"_s, u"/org/freedesktop/login1"_s, u"org.freedesktop.login1.Manager"_s, u"Ping"_s));
    QTRY_VERIFY(ping.isFinished());

    m_login1.answer = u"yes"_s;
    m_login1.refuseSet = false;
    m_login1.queries = 0;
    m_login1.sets.clear();
    m_login1.firmwareFlag = false;
    m_login1.bootLoaderEntry.clear();
}

void SystemActionsTest::offersOnlyWhatIsInstalled()
{
    const SystemActions actions;
    QVERIFY(actions.canOpenSystemMonitor());
    QVERIFY(actions.canOpenSettings());
    QVERIFY(!actions.canChangePassword());
}

void SystemActionsTest::noSettingsWhereRestricted()
{
    QVERIFY(QDir().mkpath(m_dataDir.filePath(u"config"_s)));
    QFile kdeglobals(m_dataDir.filePath(u"config/kdeglobals"_s));
    QVERIFY(kdeglobals.open(QIODevice::WriteOnly));
    kdeglobals.write("[KDE Control Module Restrictions]\nkcm_logoutscreenplus=false\n");
    kdeglobals.close();
    KSharedConfig::openConfig()->reparseConfiguration();
    const auto restore = qScopeGuard([&kdeglobals] {
        kdeglobals.remove();
        KSharedConfig::openConfig()->reparseConfiguration();
    });

    QVERIFY(!SystemActions().canOpenSettings());
}

void SystemActionsTest::opensSystemMonitor()
{
    // As the launcher sets it for the greeter.
    qputenv("PLASMA_DEFAULT_SHELL", "com.gateiron.logoutscreenplus");
    const auto restore = qScopeGuard([] {
        qunsetenv("PLASMA_DEFAULT_SHELL");
    });

    SystemActions actions;
    QSignalSpy launched(&actions, &SystemActions::launched);
    actions.openSystemMonitor();
    QVERIFY(launched.wait());
    QFile environment(m_dataDir.filePath(u"launched"_s));
    QTRY_VERIFY(environment.exists());
    QVERIFY(environment.open(QIODevice::ReadOnly));
    const QByteArray recorded = environment.readAll();
    QVERIFY(recorded.contains("PATH="));
    QVERIFY(!recorded.contains("PLASMA_DEFAULT_SHELL="));
}

void SystemActionsTest::opensSettings()
{
    SystemActions actions;
    QSignalSpy launched(&actions, &SystemActions::launched);
    actions.openSettings();
    QVERIFY(launched.wait());
    QTRY_VERIFY(QFile::exists(m_dataDir.filePath(u"settings"_s)));
}

void SystemActionsTest::reportsAFailedLaunch()
{
    SystemActions actions;
    QSignalSpy launched(&actions, &SystemActions::launched);
    QSignalSpy failed(&actions, &SystemActions::failed);
    actions.changePassword();
    QVERIFY(failed.count() == 1 || failed.wait());
    QCOMPARE(launched.count(), 0);
}

void SystemActionsTest::offersRestartToFirmware_data()
{
    QTest::addColumn<QString>("answer");
    QTest::addColumn<bool>("offered");
    QTest::newRow("yes") << u"yes"_s << true;
    QTest::newRow("challenge") << u"challenge"_s << false;
    QTest::newRow("na") << u"na"_s << false;
    QTest::newRow("no") << u"no"_s << false;
    QTest::newRow("error") << QString() << false;
}

void SystemActionsTest::offersRestartToFirmware()
{
    QFETCH(QString, answer);
    QFETCH(bool, offered);
    m_login1.answer = answer;

    const SystemActions actions;
    // Each call's watcher goes once its reply has been acted on.
    QTRY_VERIFY(actions.findChildren<QDBusPendingCallWatcher *>().isEmpty());
    QCOMPARE(m_login1.queries, 1);
    QCOMPARE(actions.canRestartToFirmware(), offered);
}

void SystemActionsTest::restartsToFirmware()
{
    SystemActions actions;
    QSignalSpy ready(&actions, &SystemActions::readyToRestart);
    actions.restartToFirmware();
    QVERIFY(ready.wait());
    QCOMPARE(m_login1.sets, QList<bool>{true});
}

void SystemActionsTest::reportsARefusedFirmwareRestart()
{
    m_login1.refuseSet = true;
    SystemActions actions;
    QSignalSpy ready(&actions, &SystemActions::readyToRestart);
    QSignalSpy failed(&actions, &SystemActions::failed);
    actions.restartToFirmware();
    QVERIFY(failed.wait());
    QCOMPARE(ready.count(), 0);
}

void SystemActionsTest::offersUndo_data()
{
    QTest::addColumn<QString>("answer");
    QTest::addColumn<bool>("flag");
    QTest::addColumn<QString>("entry");
    QTest::addColumn<bool>("offered");
    QTest::newRow("flag set") << u"yes"_s << true << QString() << true;
    QTest::newRow("flag not set") << u"yes"_s << false << QString() << false;
    QTest::newRow("not allowed to set it") << u"challenge"_s << true << QString() << false;
    // systemd-boot's entry leads to the firmware whatever the flag says.
    QTest::newRow("and the firmware entry") << u"yes"_s << true << u"auto-reboot-to-firmware-setup"_s << false;
    QTest::newRow("and another entry") << u"yes"_s << true << u"arch.conf"_s << true;
}

void SystemActionsTest::offersUndo()
{
    QFETCH(QString, answer);
    QFETCH(bool, flag);
    QFETCH(QString, entry);
    QFETCH(bool, offered);
    m_login1.answer = answer;
    m_login1.firmwareFlag = flag;
    m_login1.bootLoaderEntry = entry;

    const SystemActions actions;
    QTRY_VERIFY(actions.findChildren<QDBusPendingCallWatcher *>().isEmpty());
    QCOMPARE(actions.canUndoRestartToFirmware(), offered);
}

void SystemActionsTest::undoesARestartToFirmware()
{
    m_login1.firmwareFlag = true;
    SystemActions actions;
    QTRY_VERIFY(actions.canUndoRestartToFirmware());
    QSignalSpy undone(&actions, &SystemActions::restartToFirmwareUndone);
    QSignalSpy ready(&actions, &SystemActions::readyToRestart);
    actions.undoRestartToFirmware();
    QVERIFY(undone.wait());
    QCOMPARE(m_login1.sets, QList<bool>{false});
    QCOMPARE(ready.count(), 0);
    QVERIFY(!actions.canUndoRestartToFirmware());
}

void SystemActionsTest::reportsARefusedUndo()
{
    m_login1.refuseSet = true;
    SystemActions actions;
    QSignalSpy undone(&actions, &SystemActions::restartToFirmwareUndone);
    QSignalSpy failed(&actions, &SystemActions::failed);
    actions.undoRestartToFirmware();
    QVERIFY(failed.wait());
    QCOMPARE(undone.count(), 0);
}

QTEST_GUILESS_MAIN(SystemActionsTest)

#include "systemactionstest.moc"
