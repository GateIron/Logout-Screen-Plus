// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#include "enums.h"
#include "screenstatus.h"
#include "settings.h"
#include "testmachine.h"

#include <KCModuleData>
#include <KConfig>
#include <KConfigGroup>
#include <KPluginFactory>
#include <KPluginMetaData>
#include <KQuickConfigModuleLoader>
#include <KQuickManagedConfigModule>
#include <QDir>
#include <QFile>
#include <QQmlEngine>
#include <QQuickItem>
#include <QScopeGuard>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;
using LogoutScreenPlus::Settings;

class KcmTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void init();
    void cleanup();
    void pageLoads();
    void explainsPlasmasScreen_data();
    void explainsPlasmasScreen();
    void showsSavedLayout();
    void showsSavedDefaultAction();
    void offersOnlyShownActionsAsDefault();
    void keepsHiddenSavedDefaultListed();
    void disablesLockedSetting();
    void usingPlasmaScreenDisablesTheRest();
    void appliesAndRestoresDefaults();
    void moduleDataReportsDefaults();

private:
    std::unique_ptr<KQuickManagedConfigModule> createKcm();
    static Settings *settings(KQuickManagedConfigModule *kcm);
    static QObject *findByName(KQuickManagedConfigModule *kcm, const QString &objectName);
    static QObject *findCheckBox(KQuickManagedConfigModule *kcm, const QString &text);
    void writeConfig(const QString &directory, const QString &name, const QByteArray &contents);

    QTemporaryDir m_machineDir;
    QTemporaryDir m_configDir;
    std::shared_ptr<QQmlEngine> m_engine;
};

void KcmTest::initTestCase()
{
    QVERIFY(m_machineDir.isValid());
    QVERIFY(m_configDir.isValid());
    qputenv("XDG_CONFIG_DIRS", QFile::encodeName(m_machineDir.path()));
    qputenv("XDG_CONFIG_HOME", QFile::encodeName(m_configDir.path()));
    m_engine = std::make_shared<QQmlEngine>();
}

void KcmTest::init()
{
    QTest::failOnWarning();
}

void KcmTest::cleanup()
{
    QFile::remove(m_machineDir.filePath(u"logoutscreenplusrc"_s));
    QFile::remove(m_configDir.filePath(u"logoutscreenplusrc"_s));
    QFile::remove(m_configDir.filePath(u"plasmashellrc"_s));
}

void KcmTest::writeConfig(const QString &directory, const QString &name, const QByteArray &contents)
{
    QFile file(QDir(directory).filePath(name));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(contents);
}

std::unique_ptr<KQuickManagedConfigModule> KcmTest::createKcm()
{
    const auto result = KQuickConfigModuleLoader::loadModule(KPluginMetaData(QFile::decodeName(KCM_PLUGIN)), nullptr, {}, m_engine);
    if (!result.plugin) {
        qWarning() << result.errorString;
        return nullptr;
    }
    result.plugin->load();
    return std::unique_ptr<KQuickManagedConfigModule>(qobject_cast<KQuickManagedConfigModule *>(result.plugin));
}

Settings *KcmTest::settings(KQuickManagedConfigModule *kcm)
{
    return kcm->property("settings").value<Settings *>();
}

QObject *KcmTest::findByName(KQuickManagedConfigModule *kcm, const QString &objectName)
{
    return kcm->mainUi()->findChild<QObject *>(objectName);
}

QObject *KcmTest::findCheckBox(KQuickManagedConfigModule *kcm, const QString &text)
{
    const auto children = kcm->mainUi()->findChildren<QObject *>();
    const auto checkBox = std::ranges::find_if(children, [&](const QObject *child) {
        return child->inherits("QQuickCheckBox") && child->property("text").toString() == text;
    });
    return checkBox == children.end() ? nullptr : *checkBox;
}

void KcmTest::pageLoads()
{
    const auto kcm = createKcm();
    QVERIFY(kcm);
    QVERIFY(kcm->mainUi());
    QCOMPARE(kcm->errorString(), QString());
}

enum class Change {
    None,
    ChosenInSettings,
    SessionShell,
    ShellOverride,
    PackageMissing,
    PackageShadowed,
    NoGreeter,
    NoVerdict,
    CheckFailed,
    StaleVerdict,
    NotInSession,
};

void KcmTest::explainsPlasmasScreen_data()
{
    QTest::addColumn<Change>("change");
    QTest::addColumn<QString>("message"); // part of it; empty: no message

    QTest::newRow("in use") << Change::None << QString();
    QTest::newRow("chosen here, which the page shows already") << Change::ChosenInSettings << QString();
    QTest::newRow("a session on another shell") << Change::SessionShell << u"this session uses the desktop shell “org.kde.plasma.mobileshell”"_s;
    QTest::newRow("a shell override") << Change::ShellOverride << u"Plasma is set to use the desktop shell “org.kde.plasma.mobileshell”"_s;
    QTest::newRow("the package missing") << Change::PackageMissing << u"screen is missing"_s;
    QTest::newRow("another copy first") << Change::PackageShadowed << u"another copy"_s;
    QTest::newRow("no greeter") << Change::NoGreeter << u"logout greeter was not found"_s;
    QTest::newRow("no verdict") << Change::NoVerdict << u"until Logout Screen Plus has been checked"_s;
    QTest::newRow("the check failed") << Change::CheckFailed << u"does not work with this version of Plasma: the greeter no longer has maysd"_s;
    QTest::newRow("a stale verdict") << Change::StaleVerdict << u"until Logout Screen Plus has been checked"_s;
    QTest::newRow("a session started before") << Change::NotInSession << u"Log out and back in"_s;
}

void KcmTest::explainsPlasmasScreen()
{
    QFETCH(Change, change);
    QFETCH(QString, message);

    TestMachine machine;
    // The page's own settings stay where this test keeps them.
    qputenv("XDG_CONFIG_DIRS", QFile::encodeName(m_machineDir.path()));
    qputenv("XDG_CONFIG_HOME", QFile::encodeName(m_configDir.path()));
    const QByteArray dataDirs = qgetenv("XDG_DATA_DIRS");
    const auto restore = qScopeGuard([dataDirs] {
        qunsetenv("PLASMA_DEFAULT_SHELL");
        qputenv("XDG_DATA_DIRS", dataDirs);
    });

    switch (change) {
    case Change::None:
        break;
    case Change::ChosenInSettings:
        writeConfig(m_configDir.path(), u"logoutscreenplusrc"_s, "[General]\nUsePlasmaScreen=true\n");
        break;
    case Change::SessionShell:
        qputenv("PLASMA_DEFAULT_SHELL", "org.kde.plasma.mobileshell");
        break;
    case Change::ShellOverride:
        writeConfig(m_configDir.path(), u"plasmashellrc"_s, "[Shell]\nShellPackage=org.kde.plasma.mobileshell\n");
        break;
    case Change::PackageMissing:
        QVERIFY(QDir(machine.paths.installedPackage).removeRecursively());
        break;
    case Change::PackageShadowed:
        machine.write(u"home/plasma/shells/com.gateiron.logoutscreenplus/metadata.json"_s, TestMachine::metadata.toByteArray());
        break;
    case Change::NoGreeter:
        QVERIFY(QFile::remove(machine.greeter));
        break;
    case Change::NoVerdict:
        QVERIFY(QFile::remove(machine.paths.verdictDir + u"/verdict"_s));
        break;
    case Change::CheckFailed:
        machine.writeVerdict(false);
        break;
    case Change::StaleVerdict:
        machine.writeVerdict(true, {}, QByteArray(64, '0'));
        break;
    case Change::NotInSession:
        qputenv("XDG_DATA_DIRS", QFile::encodeName(machine.path(u"share"_s)));
        break;
    }

    const auto kcm = createKcm();
    QVERIFY(kcm);
    auto *status = kcm->findChild<LogoutScreenPlus::ScreenStatus *>();
    QVERIFY(status);
    status->refresh(machine.paths);

    const QObject *header = findByName(kcm.get(), u"screenMessage"_s);
    QVERIFY(header);
    if (message.isEmpty()) {
        QVERIFY(!header->property("visible").toBool());
    } else {
        QVERIFY(header->property("visible").toBool());
        QVERIFY2(header->property("text").toString().contains(message), qPrintable(header->property("text").toString()));
    }
}

void KcmTest::showsSavedLayout()
{
    writeConfig(m_configDir.path(), u"logoutscreenplusrc"_s, "[General]\nLayout=CachyOSInspired\n");

    const auto kcm = createKcm();
    QVERIFY(kcm);
    const QObject *comboBox = findByName(kcm.get(), u"layoutComboBox"_s);
    QVERIFY(comboBox);
    QCOMPARE(comboBox->property("currentValue").toInt(), int(LogoutScreenPlus::Layout::CachyOSInspired));
}

void KcmTest::showsSavedDefaultAction()
{
    writeConfig(m_configDir.path(), u"logoutscreenplusrc"_s, "[General]\nDefaultAction=Restart\n");

    const auto kcm = createKcm();
    QVERIFY(kcm);
    const QObject *comboBox = findByName(kcm.get(), u"defaultActionComboBox"_s);
    QVERIFY(comboBox);
    QCOMPARE(comboBox->property("currentValue").toInt(), int(LogoutScreenPlus::DefaultAction::Restart));
}

void KcmTest::offersOnlyShownActionsAsDefault()
{
    writeConfig(m_configDir.path(), u"logoutscreenplusrc"_s, "[General]\nDefaultAction=ShutDown\n");

    const auto kcm = createKcm();
    QVERIFY(kcm);
    const QObject *comboBox = findByName(kcm.get(), u"defaultActionComboBox"_s);
    QVERIFY(comboBox);
    QCOMPARE(comboBox->property("count").toInt(), 6);

    settings(kcm.get())->setShowSleep(false);
    settings(kcm.get())->setShowHibernate(false);
    QCOMPARE(comboBox->property("count").toInt(), 4);
    QCOMPARE(comboBox->property("currentValue").toInt(), int(LogoutScreenPlus::DefaultAction::ShutDown));
}

void KcmTest::keepsHiddenSavedDefaultListed()
{
    writeConfig(m_configDir.path(), u"logoutscreenplusrc"_s, "[General]\nDefaultAction=ShutDown\n");

    const auto kcm = createKcm();
    QVERIFY(kcm);
    const QObject *comboBox = findByName(kcm.get(), u"defaultActionComboBox"_s);
    const QObject *hint = findByName(kcm.get(), u"defaultActionHint"_s);
    QVERIFY(comboBox);
    QVERIFY(hint);
    QCOMPARE(hint->property("visible").toBool(), false);

    settings(kcm.get())->setShowShutDown(false);
    QCOMPARE(comboBox->property("count").toInt(), 6);
    QCOMPARE(comboBox->property("currentValue").toInt(), int(LogoutScreenPlus::DefaultAction::ShutDown));
    QCOMPARE(hint->property("visible").toBool(), true);
    QVERIFY(hint->property("text").toString().contains(u"Lock or Switch User"_s));

    settings(kcm.get())->setShowLockOrSwitchUser(false);
    QVERIFY(hint->property("text").toString().contains(u"Log Out"_s));
    settings(kcm.get())->setShowLockOrSwitchUser(true);

    settings(kcm.get())->setDefaultAction(LogoutScreenPlus::DefaultAction::Restart);
    QCOMPARE(comboBox->property("count").toInt(), 5);
    QCOMPARE(comboBox->property("currentValue").toInt(), int(LogoutScreenPlus::DefaultAction::Restart));
    QCOMPARE(hint->property("visible").toBool(), false);
}

void KcmTest::disablesLockedSetting()
{
    writeConfig(m_machineDir.path(), u"logoutscreenplusrc"_s, "[Actions]\nShowSleep[$i]=false\n");

    const auto kcm = createKcm();
    QVERIFY(kcm);
    const QObject *sleep = findCheckBox(kcm.get(), u"Sleep"_s);
    const QObject *hibernate = findCheckBox(kcm.get(), u"Hibernate"_s);
    QVERIFY(sleep);
    QVERIFY(hibernate);
    QCOMPARE(sleep->property("enabled").toBool(), false);
    QCOMPARE(sleep->property("checked").toBool(), false);
    QCOMPARE(hibernate->property("enabled").toBool(), true);
}

void KcmTest::usingPlasmaScreenDisablesTheRest()
{
    writeConfig(m_configDir.path(), u"logoutscreenplusrc"_s, "[General]\nUsePlasmaScreen=true\n");

    const auto kcm = createKcm();
    QVERIFY(kcm);
    QCOMPARE(findCheckBox(kcm.get(), u"Use Plasma's own logout screen"_s)->property("enabled").toBool(), true);
    QCOMPARE(findCheckBox(kcm.get(), u"Hibernate"_s)->property("enabled").toBool(), false);
    QCOMPARE(findByName(kcm.get(), u"layoutComboBox"_s)->property("enabled").toBool(), false);
    QCOMPARE(findByName(kcm.get(), u"defaultActionComboBox"_s)->property("enabled").toBool(), false);
}

void KcmTest::appliesAndRestoresDefaults()
{
    const auto kcm = createKcm();
    QVERIFY(kcm);
    QVERIFY(!kcm->needsSave());

    settings(kcm.get())->setShowSystemMonitor(true);
    QTRY_VERIFY(kcm->needsSave());
    kcm->save();
    QTRY_VERIFY(!kcm->needsSave());
    QCOMPARE(KConfig(u"logoutscreenplusrc"_s).group(u"Actions"_s).readEntry("ShowSystemMonitor", false), true);

    kcm->defaults();
    QCOMPARE(settings(kcm.get())->showSystemMonitor(), false);
    QTRY_VERIFY(kcm->representsDefaults());
    QTRY_VERIFY(kcm->needsSave());
}

void KcmTest::moduleDataReportsDefaults()
{
    const KPluginMetaData metaData(QFile::decodeName(KCM_PLUGIN));
    {
        const auto data = KPluginFactory::instantiatePlugin<KCModuleData>(metaData).plugin;
        QVERIFY(data);
        QTRY_VERIFY(data->isDefaults());
        delete data;
    }

    writeConfig(m_configDir.path(), u"logoutscreenplusrc"_s, "[Actions]\nShowSystemMonitor=true\n");
    const std::unique_ptr<KCModuleData> data(KPluginFactory::instantiatePlugin<KCModuleData>(metaData).plugin);
    QVERIFY(data);
    QTRY_VERIFY(!data->isDefaults());
}

QTEST_MAIN(KcmTest)

#include "kcmtest.moc"
