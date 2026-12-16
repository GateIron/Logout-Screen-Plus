// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#include "namescan.h"
#include "greeterinterface.h"

#include <QStringEncoder>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;
namespace GI = LogoutScreenPlus::GreeterInterface;

class NameScanTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init();
    void findsEveryName();
    void reportsAMissingProperty();
    void reportsAMissingSignal();
    void aPropertyIsNotFoundInsideALongerOne();
    void wrongEncodingDoesNotCount();
    void reportsAGreeterWithoutContextProperties();
    void reportsAnUnreadableBinary();

private:
    // A stand-in for the greeter's binary: every name the way the greeter
    // stores it, between unrelated bytes, less any name in leaveOut; or with
    // properties stored the way signals are and the other way round.
    QString fixture(const QStringList &leaveOut = {}, bool swapEncodings = false);

    QTemporaryDir m_dir;
    int m_count = 0;
};

static QString str(std::string_view text)
{
    return QString::fromUtf8(text.data(), qsizetype(text.size()));
}

void NameScanTest::init()
{
    QVERIFY(m_dir.isValid());
}

QString NameScanTest::fixture(const QStringList &leaveOut, bool swapEncodings)
{
    QStringEncoder utf16le(QStringEncoder::Utf16LE);
    QByteArray binary(
        "\x7f"
        "ELF");
    const auto add = [&](const QString &name, bool asUtf16) {
        if (!leaveOut.contains(name)) {
            // As QStringLiteral and SIGNAL() store them
            binary += QByteArray(13, '\x90') + (asUtf16 ? QByteArray(QByteArray(utf16le(name)) + QByteArray(2, '\0')) : QByteArray('2' + name.toUtf8() + '\0'));
        }
    };
    for (const GI::Context::ContextProperty &property : GI::Context::contextProperties) {
        add(str(property.name), !swapEncodings);
    }
    for (const GI::Context::MapKey &key : GI::Context::mapKeys) {
        add(str(key.key), !swapEncodings);
    }
    for (std::string_view signature : GI::Context::signalSignatures) {
        add(str(signature), swapEncodings);
    }

    const QString path = m_dir.filePath(u"greeter-%1"_s.arg(++m_count));
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(binary) != binary.size()) {
        qFatal("cannot write %s", qPrintable(path));
    }
    return path;
}

void NameScanTest::findsEveryName()
{
    const auto result = LogoutScreenPlus::NameScan::scan(fixture());
    QVERIFY2(result.ok(), qPrintable(result.missing.join(u", "_s) + result.error));
}

void NameScanTest::reportsAMissingProperty()
{
    const auto result = LogoutScreenPlus::NameScan::scan(fixture({u"softwareUpdatePending"_s, u"HibernateState"_s}));
    QCOMPARE(result.missing, (QStringList{u"softwareUpdatePending"_s, u"HibernateState"_s}));
    QVERIFY(result.error.isEmpty());
}

void NameScanTest::reportsAMissingSignal()
{
    const auto result = LogoutScreenPlus::NameScan::scan(fixture({u"lockScreenRequested()"_s}));
    QCOMPARE(result.missing, QStringList{u"lockScreenRequested()"_s});
}

// The map keys ShutdownTypeDefault and so on begin with the property's name.
void NameScanTest::aPropertyIsNotFoundInsideALongerOne()
{
    const auto result = LogoutScreenPlus::NameScan::scan(fixture({u"ShutdownType"_s}));
    QCOMPARE(result.missing, QStringList{u"ShutdownType"_s});
}

void NameScanTest::wrongEncodingDoesNotCount()
{
    const auto result = LogoutScreenPlus::NameScan::scan(fixture({}, true));
    QCOMPARE(result.missing.size(), qsizetype(GI::Context::contextProperties.size() + GI::Context::mapKeys.size() + GI::Context::signalSignatures.size()));
}

// A greeter that gives the screen its data some other way, through QML
// imports, has none of the names.
void NameScanTest::reportsAGreeterWithoutContextProperties()
{
    QStringList everything;
    for (const GI::Context::ContextProperty &property : GI::Context::contextProperties) {
        everything << str(property.name);
    }
    for (const GI::Context::MapKey &key : GI::Context::mapKeys) {
        everything << str(key.key);
    }
    for (std::string_view signature : GI::Context::signalSignatures) {
        everything << str(signature);
    }
    const auto result = LogoutScreenPlus::NameScan::scan(fixture(everything));
    QCOMPARE(result.missing, everything);
}

void NameScanTest::reportsAnUnreadableBinary()
{
    const auto result = LogoutScreenPlus::NameScan::scan(m_dir.filePath(u"no-such-greeter"_s));
    QVERIFY(!result.ok());
    QVERIFY(!result.error.isEmpty());
}

QTEST_GUILESS_MAIN(NameScanTest)

#include "namescantest.moc"
