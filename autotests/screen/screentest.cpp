// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#include "fakegreeter.h"
#include "testgreeter.h"

#include <KLocalizedQmlContext>
#include <KSharedConfig>
#include <QFile>
#include <QGuiApplication>
#include <QQmlContext>
#include <QQmlEngine>
#include <QScreen>
#include <QTemporaryDir>
#include <QTest>
#include <QWindow>
#include <QtQuickTest>

using namespace Qt::StringLiterals;
using namespace LogoutScreenPlus;

// What tst_screen.qml uses to set up the screen it tests: the greeter's
// values, the person's settings, and where the screen is.
class Harness : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QUrl screenUrl READ screenUrl CONSTANT)
    Q_PROPERTY(QUrl fakePlatformUrl READ fakePlatformUrl CONSTANT)
    Q_PROPERTY(QScreen *secondScreen READ secondScreen CONSTANT)

public:
    Harness(QQmlContext *context, const QString &configDir)
        : m_context(context)
        , m_configDir(configDir)
    {
    }

    QUrl screenUrl() const
    {
        return QUrl::fromLocalFile(QFile::decodeName(SCREEN_FILE));
    }

    QUrl fakePlatformUrl() const
    {
        return QUrl::fromLocalFile(QFile::decodeName(PLATFORM_FILE));
    }

    // The second of the two offscreen monitors CMakeLists.txt sets up.
    QScreen *secondScreen() const
    {
        return QGuiApplication::screens().value(1);
    }

    // How the screen is opened (the greeter's sdtype), and whether the
    // machine offers everything or nothing.
    Q_INVOKABLE void setGreeter(int sdtype, bool offered)
    {
        FakeGreeter::supply(m_context, {sdtype, offered});
    }

    Q_INVOKABLE void setGreeterValue(const QString &name, const QVariant &value)
    {
        TestGreeter::setValue(m_context, name.toStdString(), value);
    }

    Q_INVOKABLE void setGreeterMapValue(const QString &map, const QString &key, const QVariant &value)
    {
        TestGreeter::setMapValue(m_context, map.toStdString(), key.toStdString(), value);
    }

    // Gives a window the keyboard, as moving the pointer onto a monitor does.
    Q_INVOKABLE bool activate(QWindow *window)
    {
        window->requestActivate();
        return QTest::qWaitForWindowFocused(window);
    }

    // A key pressed on a window other than the test's own.
    Q_INVOKABLE void keyClick(QWindow *window, int key)
    {
        QTest::keyClick(window, Qt::Key(key));
    }

    // As in a right-to-left language.
    Q_INVOKABLE void setRightToLeft(bool rightToLeft)
    {
        QGuiApplication::setLayoutDirection(rightToLeft ? Qt::RightToLeft : Qt::LeftToRight);
    }

    // The person's logoutscreenplusrc; empty for the defaults.
    Q_INVOKABLE void writeSettings(const QString &contents)
    {
        QFile file(m_configDir + u"/logoutscreenplusrc"_s);
        if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            file.write(contents.toUtf8());
        }
        file.close();
        KSharedConfig::openConfig(u"logoutscreenplusrc"_s)->reparseConfiguration();
    }

private:
    QQmlContext *const m_context;
    const QString m_configDir;
};

class Setup : public QObject
{
    Q_OBJECT

public Q_SLOTS:
    void applicationAvailable()
    {
        qputenv("XDG_CONFIG_HOME", QFile::encodeName(m_configDir.path()));
        qputenv("XDG_CONFIG_DIRS", QFile::encodeName(m_configDir.filePath(u"machine"_s)));
    }

    void qmlEngineAvailable(QQmlEngine *engine)
    {
        KLocalization::setupLocalizedContext(engine);
        FakeGreeter::supply(engine->rootContext(), {});
        auto *harness = new Harness(engine->rootContext(), m_configDir.path());
        harness->setParent(engine);
        engine->rootContext()->setContextProperty(u"harness"_s, harness);
    }

private:
    QTemporaryDir m_configDir;
};

QUICK_TEST_MAIN_WITH_SETUP(screen, Setup)

#include "screentest.moc"
