// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#include "inhibitors.h"
#include "privatebus.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QSignalSpy>
#include <QTest>

#include <unistd.h>

using namespace Qt::StringLiterals;
using LogoutScreenPlus::Inhibitor;
using LogoutScreenPlus::Inhibitors;

// Stands in for logind's manager on a private bus, for the calls Inhibitors makes.
class Login1 : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.login1.Manager")

public:
    QList<Inhibitor> inhibitors;

    // As logind does whenever a lock is taken or released.
    void announce(QDBusConnection bus) const
    {
        QDBusMessage changed = QDBusMessage::createSignal(u"/org/freedesktop/login1"_s, u"org.freedesktop.DBus.Properties"_s, u"PropertiesChanged"_s);
        changed.setArguments({u"org.freedesktop.login1.Manager"_s, QVariantMap{{u"NCurrentInhibitors"_s, quint64(inhibitors.size())}}, QStringList()});
        bus.send(changed);
    }

public Q_SLOTS:
    QList<Inhibitor> ListInhibitors() const
    {
        return inhibitors;
    }
};

class InhibitorsTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void cleanupTestCase();
    void init();
    void listsWhoAndWhy();
    void onlyWhatHoldsOffThisSession_data();
    void onlyWhatHoldsOffThisSession();
    void followsLocksAsTheyComeAndGo();

private:
    QDBusConnection fakes() const;

    PrivateBus m_bus;
    Login1 m_login1;
};

static QVariantMap holder(const QString &who, const QString &why)
{
    return {{u"who"_s, who}, {u"why"_s, why}};
}

static Inhibitor lock(const QString &what, const QString &mode, uint uid = 0)
{
    return {.what = what, .who = u"SaferUpdate"_s, .why = u"Installing updates"_s, .mode = mode, .uid = uid, .pid = 4242};
}

QDBusConnection InhibitorsTest::fakes() const
{
    return QDBusConnection(u"fakes"_s);
}

void InhibitorsTest::initTestCase()
{
    const QByteArray address = m_bus.start();
    QVERIFY(!address.isEmpty());
    qDBusRegisterMetaType<Inhibitor>();
    qDBusRegisterMetaType<QList<Inhibitor>>();
    QDBusConnection bus = QDBusConnection::connectToBus(QString::fromUtf8(address), u"fakes"_s);
    QVERIFY(bus.isConnected());
    QVERIFY(bus.registerObject(u"/org/freedesktop/login1"_s, &m_login1, QDBusConnection::ExportAllSlots));
    QVERIFY(bus.registerService(u"org.freedesktop.login1"_s));
}

void InhibitorsTest::cleanupTestCase()
{
    QDBusConnection::disconnectFromBus(u"fakes"_s);
}

void InhibitorsTest::init()
{
    m_login1.inhibitors.clear();
}

void InhibitorsTest::listsWhoAndWhy()
{
    // A program holding two locks is one holder.
    m_login1.inhibitors = {lock(u"shutdown"_s, u"block"_s), lock(u"sleep"_s, u"block"_s), lock(u"shutdown"_s, u"block"_s)};
    m_login1.inhibitors[1].who = u"Disc Burner"_s;
    m_login1.inhibitors[1].why = u"Writing a disc"_s;
    const Inhibitors inhibitors;
    QSignalSpy changed(&inhibitors, &Inhibitors::changed);
    QVERIFY(changed.wait());
    QCOMPARE(inhibitors.shutdown(), QVariantList{holder(u"SaferUpdate"_s, u"Installing updates"_s)});
    QCOMPARE(inhibitors.sleep(), QVariantList{holder(u"Disc Burner"_s, u"Writing a disc"_s)});
}

void InhibitorsTest::onlyWhatHoldsOffThisSession_data()
{
    QTest::addColumn<Inhibitor>("inhibitor");
    QTest::addColumn<bool>("shutdown");
    QTest::addColumn<bool>("sleep");
    QTest::newRow("block") << lock(u"shutdown"_s, u"block"_s) << true << false;
    QTest::newRow("block, ours") << lock(u"shutdown"_s, u"block"_s, getuid()) << true << false;
    QTest::newRow("block, both") << lock(u"idle:sleep:shutdown"_s, u"block"_s) << true << true;
    QTest::newRow("delay") << lock(u"shutdown:sleep"_s, u"delay"_s) << false << false;
    QTest::newRow("block-weak, another user's") << lock(u"shutdown"_s, u"block-weak"_s, getuid() + 1) << true << false;
    QTest::newRow("block-weak, ours") << lock(u"shutdown"_s, u"block-weak"_s, getuid()) << false << false;
    QTest::newRow("keys and lid") << lock(u"handle-power-key:handle-lid-switch"_s, u"block"_s) << false << false;
    QTest::newRow("idle") << lock(u"idle"_s, u"block"_s) << false << false;
}

void InhibitorsTest::onlyWhatHoldsOffThisSession()
{
    QFETCH(Inhibitor, inhibitor);
    QFETCH(bool, shutdown);
    QFETCH(bool, sleep);
    // A second lock that always holds off a shutdown, so that the list
    // changes and its answer is known to have arrived.
    m_login1.inhibitors = {inhibitor, lock(u"shutdown"_s, u"block"_s)};
    m_login1.inhibitors[1].who = u"Marker"_s;

    const Inhibitors inhibitors;
    QTRY_VERIFY(!inhibitors.shutdown().isEmpty());
    QCOMPARE(inhibitors.shutdown().size(), shutdown ? 2 : 1);
    QCOMPARE(inhibitors.sleep().size(), sleep ? 1 : 0);
}

void InhibitorsTest::followsLocksAsTheyComeAndGo()
{
    m_login1.inhibitors = {lock(u"shutdown"_s, u"block"_s)};
    const Inhibitors inhibitors;
    QSignalSpy changed(&inhibitors, &Inhibitors::changed);
    // Its first answer came after it asked for the signal, so the bus has the
    // match rule before anything is announced.
    QTRY_COMPARE(inhibitors.shutdown().size(), 1);

    m_login1.inhibitors.append(lock(u"shutdown"_s, u"block"_s));
    m_login1.inhibitors[1].who = u"Disc Burner"_s;
    m_login1.announce(fakes());
    QTRY_COMPARE(inhibitors.shutdown().size(), 2);

    // One of two holders going leaves logind's BlockInhibited as it was.
    m_login1.inhibitors.removeFirst();
    m_login1.announce(fakes());
    QTRY_COMPARE(inhibitors.shutdown().size(), 1);
    QCOMPARE(inhibitors.shutdown().first().toMap().value(u"who"_s), u"Disc Burner"_s);

    m_login1.inhibitors.clear();
    m_login1.announce(fakes());
    QTRY_VERIFY(inhibitors.shutdown().isEmpty());
    QCOMPARE(changed.count(), 4);
}

QTEST_GUILESS_MAIN(InhibitorsTest)

#include "inhibitorstest.moc"
