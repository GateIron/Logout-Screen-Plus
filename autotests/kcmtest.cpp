// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#include "enums.h"
#include "settings.h"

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
    void reportsShellOverride();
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
    QCOMPARE(kcm->property("shellOverride").toString(), QString());
}

void KcmTest::reportsShellOverride()
{
    writeConfig(m_configDir.path(), u"plasmashellrc"_s, "[Shell]\nShellPackage=org.kde.plasma.mobileshell\n");

    const auto kcm = createKcm();
    QVERIFY(kcm);
    QCOMPARE(kcm->property("shellOverride").toString(), u"org.kde.plasma.mobileshell"_s);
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
