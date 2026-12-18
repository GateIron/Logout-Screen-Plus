// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#include "screenload.h"
#include "fakegreeter.h"
#include "greeterinterface.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQmlPropertyMap>
#include <QScopeGuard>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;
namespace GI = LogoutScreenPlus::GreeterInterface;

class ScreenLoadTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void fakeGreeterSuppliesEveryName();
    void loads_data();
    void loads();
    void loadsEveryVariant();
    void readsTheVariantsAlone();

private:
    // The good fixture with `from` replaced by `to`: broken screens are made
    // here rather than kept in the tree, where qmllint would check them.
    void writeBroken(const QString &name, const QString &from, const QString &to);

    QTemporaryDir m_broken;
};

static QString str(std::string_view text)
{
    return QString::fromUtf8(text.data(), qsizetype(text.size()));
}

static QByteArray readFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        qFatal("cannot read %s", qPrintable(path));
    }
    return file.readAll();
}

static void writeFile(const QString &path, const QByteArray &data)
{
    QDir().mkpath(QFileInfo(path).path());
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size()) {
        qFatal("cannot write %s", qPrintable(path));
    }
}

void ScreenLoadTest::writeBroken(const QString &name, const QString &from, const QString &to)
{
    const QString good = QFINDTESTDATA(u"data/good"_s);
    QString qml = QString::fromUtf8(readFile(good + u"/contents/logout/Logout.qml"_s));
    QVERIFY2(qml.contains(from), qPrintable(from));
    qml.replace(from, to);
    writeFile(m_broken.filePath(name + u"/metadata.json"_s), readFile(good + u"/metadata.json"_s));
    writeFile(m_broken.filePath(name + u"/contents/logout/Logout.qml"_s), qml.toUtf8());
}

void ScreenLoadTest::initTestCase()
{
    QVERIFY(m_broken.isValid());
    writeBroken(u"syntax-error"_s, u"    }\n}\n"_s, u"    }\n"_s);
    writeBroken(u"runtime-error"_s, u"text: ["_s, u"text: [nameTheGreeterDropped, "_s);
    writeBroken(u"missing-signal"_s, u"    signal lockScreenRequested\n"_s, QString());
    writeBroken(u"console-error"_s, u"    Text {"_s, u"    Component.onCompleted: console.error(\"something is wrong\")\n\n    Text {"_s);
}

void ScreenLoadTest::fakeGreeterSuppliesEveryName()
{
    QQmlEngine engine;
    QQmlContext context(&engine);
    LogoutScreenPlus::FakeGreeter::supply(&context, {});
    for (const GI::Context::ContextProperty &property : GI::Context::contextProperties) {
        QVERIFY2(context.contextProperty(str(property.name)).isValid(), property.name.data());
    }
    for (const GI::Context::MapKey &key : GI::Context::mapKeys) {
        const auto *map = context.contextProperty(str(key.map)).value<QQmlPropertyMap *>();
        QVERIFY2(map && map->contains(str(key.key)), key.key.data());
    }
}

void ScreenLoadTest::loads_data()
{
    QTest::addColumn<QString>("package");
    QTest::addColumn<QString>("problem"); // empty: loads cleanly

    QTest::newRow("good") << QFINDTESTDATA(u"data/good"_s) << QString();
    QTest::newRow("syntax error") << m_broken.filePath(u"syntax-error"_s) << u"Expected token"_s;
    QTest::newRow("runtime error") << m_broken.filePath(u"runtime-error"_s) << u"nameTheGreeterDropped is not defined"_s;
    QTest::newRow("missing signal") << m_broken.filePath(u"missing-signal"_s) << u"no signal lockScreenRequested()"_s;
    QTest::newRow("console error") << m_broken.filePath(u"console-error"_s) << u"something is wrong"_s;
    QTest::newRow("no screen of its own") << QFINDTESTDATA(u"data/no-screen"_s) << u"has no logout screen of its own"_s;
    QTest::newRow("not a package") << u"no-such-package"_s << u"is not a Plasma/Shell package"_s;
}

void ScreenLoadTest::loads()
{
    QFETCH(QString, package);
    QFETCH(QString, problem);

    const QStringList problems = LogoutScreenPlus::ScreenLoad::check(package);
    if (problem.isEmpty()) {
        QVERIFY2(problems.isEmpty(), qPrintable(problems.join(u'\n')));
    } else {
        QVERIFY2(!problems.filter(problem).isEmpty(), qPrintable(u"expected \"%1\" among:\n%2"_s.arg(problem, problems.join(u'\n'))));
    }
}

void ScreenLoadTest::loadsEveryVariant()
{
    const QString package = QFINDTESTDATA(u"data/settings"_s);
    const QByteArray hidden = "[Actions]\nShowSystemMonitor=false\n";
    const QByteArray shown = "[Actions]\nShowSystemMonitor=true\n";

    const QStringList clean = LogoutScreenPlus::ScreenLoad::check(package, {hidden, hidden});
    QVERIFY2(clean.isEmpty(), qPrintable(clean.join(u'\n')));

    const QStringList broken = LogoutScreenPlus::ScreenLoad::check(package, {hidden, shown});
    QVERIFY2(!broken.filter(u"broken with System Monitor shown"_s).isEmpty(), qPrintable(broken.join(u'\n')));
}

// Neither the caller's settings nor an administrator's locked default
// reach the screen, and the caller's are left as they were.
void ScreenLoadTest::readsTheVariantsAlone()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QByteArray own = "[Actions]\nShowSystemMonitor=true\n";
    writeFile(dir.filePath(u"home/logoutscreenplusrc"_s), own);
    writeFile(dir.filePath(u"xdg/logoutscreenplusrc"_s), "[Actions]\nShowSystemMonitor[$i]=true\n");
    const QByteArray home = QFile::encodeName(dir.filePath(u"home"_s));
    const QByteArray dirs = QFile::encodeName(dir.filePath(u"xdg"_s));
    qputenv("XDG_CONFIG_HOME", home);
    // Not set at all, so that the check must leave it so: Qt reads /etc/xdg.
    qunsetenv("XDG_CONFIG_DIRS");
    const auto restore = qScopeGuard([] {
        qunsetenv("XDG_CONFIG_HOME");
    });

    const QString package = QFINDTESTDATA(u"data/settings"_s);
    const QStringList problems = LogoutScreenPlus::ScreenLoad::check(package, {QByteArray(), "[Actions]\nShowSystemMonitor=false\n"});
    QVERIFY2(problems.isEmpty(), qPrintable(problems.join(u'\n')));
    QCOMPARE(readFile(dir.filePath(u"home/logoutscreenplusrc"_s)), own);
    QCOMPARE(qgetenv("XDG_CONFIG_HOME"), home);
    QVERIFY(!qEnvironmentVariableIsSet("XDG_CONFIG_DIRS"));

    // An administrator's locked default does not reach it either.
    qputenv("XDG_CONFIG_DIRS", dirs);
    const auto unsetDirs = qScopeGuard([] {
        qunsetenv("XDG_CONFIG_DIRS");
    });
    const QStringList locked = LogoutScreenPlus::ScreenLoad::check(package, {QByteArray()});
    QVERIFY2(locked.isEmpty(), qPrintable(locked.join(u'\n')));
    QCOMPARE(qgetenv("XDG_CONFIG_DIRS"), dirs);
}

QTEST_MAIN(ScreenLoadTest)

#include "screenloadtest.moc"
