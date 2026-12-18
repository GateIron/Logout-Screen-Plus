// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#include "screenchoice.h"
#include "screenstatus.h"
#include "testmachine.h"

#include <QTest>

using namespace Qt::StringLiterals;
using namespace LogoutScreenPlus;

class ScreenChoiceTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init();
    void cleanup();
    void inUse();
    void chosenInSettings_data();
    void chosenInSettings();
    void sessionShell();
    void sessionNamingTheDesktopShell();
    void shellOverride_data();
    void shellOverride();
    void packageMissing();
    void packageShadowed();
    void packageIncomplete();
    void noGreeter();
    void noVerdict();
    void checkFailed();
    void verdictStale_data();
    void verdictStale();
    void notInSession();

private:
    std::unique_ptr<TestMachine> m_machine;
};

void ScreenChoiceTest::init()
{
    m_machine = std::make_unique<TestMachine>();
}

void ScreenChoiceTest::cleanup()
{
    m_machine.reset();
}

void ScreenChoiceTest::inUse()
{
    const Choice choice = chooseScreen(m_machine->installation);
    QCOMPARE(choice.reason, ScreenChoice::InUse);
    QCOMPARE(choice.greeter, m_machine->greeter);
}

void ScreenChoiceTest::chosenInSettings_data()
{
    QTest::addColumn<QString>("folder");
    QTest::addColumn<QByteArray>("value");
    QTest::newRow("true") << u"config"_s << QByteArray("true");
    QTest::newRow("1, as KConfig reads it") << u"config"_s << QByteArray("1");
    QTest::newRow("machine-wide") << u"xdg"_s << QByteArray("yes");
}

void ScreenChoiceTest::chosenInSettings()
{
    QFETCH(QString, folder);
    QFETCH(QByteArray, value);
    m_machine->write(folder + u"/logoutscreenplusrc"_s, "[General]\nUsePlasmaScreen=" + value + '\n');
    QCOMPARE(chooseScreen(m_machine->installation).reason, ScreenChoice::ChosenInSettings);
}

void ScreenChoiceTest::sessionShell()
{
    qputenv("PLASMA_DEFAULT_SHELL", "org.kde.plasma.mobileshell");
    const Choice choice = chooseScreen(m_machine->installation);
    QCOMPARE(choice.reason, ScreenChoice::SessionShell);
    QCOMPARE(choice.detail, u"org.kde.plasma.mobileshell"_s);
}

void ScreenChoiceTest::sessionNamingTheDesktopShell()
{
    qputenv("PLASMA_DEFAULT_SHELL", "org.kde.plasma.desktop");
    QCOMPARE(chooseScreen(m_machine->installation).reason, ScreenChoice::InUse);
}

void ScreenChoiceTest::shellOverride_data()
{
    QTest::addColumn<QString>("file");
    QTest::newRow("plasmarc") << u"plasmarc"_s;
    QTest::newRow("plasmashellrc") << u"plasmashellrc"_s;
}

void ScreenChoiceTest::shellOverride()
{
    QFETCH(QString, file);
    m_machine->write(u"config/"_s + file, "[Shell]\nShellPackage=org.example.shell\n");
    const Choice choice = chooseScreen(m_machine->installation);
    QCOMPARE(choice.reason, ScreenChoice::ShellOverride);
    QCOMPARE(choice.detail, u"org.example.shell"_s);
}

void ScreenChoiceTest::packageMissing()
{
    QVERIFY(QDir(m_machine->installation.installedPackage).removeRecursively());
    QCOMPARE(chooseScreen(m_machine->installation).reason, ScreenChoice::PackageMissing);
}

void ScreenChoiceTest::packageShadowed()
{
    m_machine->write(u"home/plasma/shells/com.gateiron.logoutscreenplus/metadata.json"_s, TestMachine::metadata.toByteArray());
    const Choice choice = chooseScreen(m_machine->installation);
    QCOMPARE(choice.reason, ScreenChoice::PackageShadowed);
    QCOMPARE(choice.detail, QFileInfo(m_machine->path(u"home/plasma/shells/com.gateiron.logoutscreenplus"_s)).canonicalFilePath());
}

void ScreenChoiceTest::packageIncomplete()
{
    QVERIFY(QFile::remove(m_machine->installation.installedPackage + u"/contents/logout/Logout.qml"_s));
    QCOMPARE(chooseScreen(m_machine->installation).reason, ScreenChoice::PackageIncomplete);
}

void ScreenChoiceTest::noGreeter()
{
    QVERIFY(QFile::remove(m_machine->greeter));
    const Choice choice = chooseScreen(m_machine->installation);
    QCOMPARE(choice.reason, ScreenChoice::NoGreeter);
    QVERIFY(choice.greeter.isEmpty());
}

void ScreenChoiceTest::noVerdict()
{
    QVERIFY(QFile::remove(m_machine->installation.verdictDir + u"/verdict"_s));
    QCOMPARE(chooseScreen(m_machine->installation).reason, ScreenChoice::NoVerdict);
}

void ScreenChoiceTest::checkFailed()
{
    m_machine->writeVerdict(false);
    const Choice choice = chooseScreen(m_machine->installation);
    QCOMPARE(choice.reason, ScreenChoice::CheckFailed);
    QCOMPARE(choice.detail, u"the greeter no longer has maysd"_s);
}

void ScreenChoiceTest::verdictStale_data()
{
    QTest::addColumn<QString>("greeter");
    QTest::addColumn<QByteArray>("sha256");
    QTest::addColumn<QString>("version");
    QTest::newRow("the greeter changed") << QString() << QByteArray(64, '0') << QString();
    QTest::newRow("another greeter") << u"/usr/lib/ksmserver-logout-greeter"_s << QByteArray() << QString();
    QTest::newRow("another version") << QString() << QByteArray() << u"0.0.9"_s;
    QTest::newRow("no hash") << QString() << QByteArray("") << QString();
}

void ScreenChoiceTest::verdictStale()
{
    QFETCH(QString, greeter);
    QFETCH(QByteArray, sha256);
    QFETCH(QString, version);
    m_machine->writeVerdict(true, greeter, sha256, version);
    QCOMPARE(chooseScreen(m_machine->installation).reason, ScreenChoice::VerdictStale);
}

// The settings page also asks whether this session would start it at all.
void ScreenChoiceTest::notInSession()
{
    ScreenStatus status;
    status.refresh(m_machine->installation);
    QCOMPARE(status.reason(), ScreenChoice::InUse);

    qputenv("XDG_DATA_DIRS", QFile::encodeName(m_machine->path(u"share"_s)));
    QCOMPARE(chooseScreen(m_machine->installation).reason, ScreenChoice::InUse);
    status.refresh(m_machine->installation);
    QCOMPARE(status.reason(), ScreenChoice::NotInSession);
}

QTEST_GUILESS_MAIN(ScreenChoiceTest)

#include "screenchoicetest.moc"
