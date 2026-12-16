// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#include <KPackage/Package>
#include <KPackage/PackageLoader>
#include <KPluginMetaData>
#include <QTest>

using namespace Qt::StringLiterals;

class ShellPackageTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void loadsAsShellPackageWithLogoutScreen();
};

void ShellPackageTest::loadsAsShellPackageWithLogoutScreen()
{
    const KPackage::Package package = KPackage::PackageLoader::self()->loadPackage(u"Plasma/Shell"_s, QFINDTESTDATA(u"../shell"_s));

    QVERIFY(package.isValid());
    QCOMPARE(package.metadata().pluginId(), QLatin1StringView(SHELL_PACKAGE_ID));
    QCOMPARE(package.fallbackPackage().metadata().pluginId(), u"org.kde.plasma.desktop"_s);
    QVERIFY(!package.filePath("logoutmainscript").isEmpty());
}

QTEST_GUILESS_MAIN(ShellPackageTest)

#include "shellpackagetest.moc"
