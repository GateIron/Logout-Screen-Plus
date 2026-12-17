// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#include "verdict.h"

#include <QDir>
#include <QProcess>
#include <QTemporaryDir>
#include <QTest>

#include <sys/stat.h>

using namespace Qt::StringLiterals;

class VerdictTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void writesAndReplaces();
    void readableWhateverTheUmask();
    void readsInPosixSh();
    void hashesTheGreeter();
    void discardsTheOldVerdict();
};

static LogoutScreenPlus::Verdict sample(bool pass)
{
    LogoutScreenPlus::Verdict verdict;
    verdict.pass = pass;
    verdict.greeter = u"/usr/lib/ksmserver-logout-greeter"_s;
    verdict.greeterSha256 = QByteArray(64, 'a');
    verdict.version = u"0.1.0"_s;
    verdict.checked = QDateTime(QDate(2026, 12, 16), QTime(20, 30), QTimeZone::UTC);
    if (!pass) {
        verdict.reasons = {u"the greeter no longer has maysd"_s, u"Logout.qml:3: a problem\nover two lines"_s};
    }
    return verdict;
}

void VerdictTest::writesAndReplaces()
{
    QTemporaryDir tmp;
    const QString dir = tmp.filePath(u"var/lib/logout-screen-plus"_s);
    QString error;

    QVERIFY2(sample(false).write(dir, &error), qPrintable(error));
    QVERIFY2(sample(true).write(dir, &error), qPrintable(error));

    // Only the verdict: QSaveFile's temporary file is renamed over it.
    QCOMPARE(QDir(dir).entryList(QDir::Files | QDir::Hidden), QStringList{u"verdict"_s});
    QFile file(dir + u"/verdict"_s);
    QVERIFY(file.open(QIODevice::ReadOnly));
    QCOMPARE(file.readAll(),
             "# Written by logout-screen-plus-check; read by the Logout Screen Plus greeter launcher.\n"
             "result=pass\n"
             "greeter=/usr/lib/ksmserver-logout-greeter\n"
             "greeter_sha256=" + QByteArray(64, 'a') + "\n"
             "version=0.1.0\n"
             "checked=2026-12-16T20:30:00Z\n");
}

// The launcher reads it as the person signed in, not as root.
void VerdictTest::readableWhateverTheUmask()
{
    QTemporaryDir tmp;
    const QString dir = tmp.filePath(u"logout-screen-plus"_s);
    const mode_t previous = umask(077);
    QString error;
    const bool written = sample(true).write(dir, &error);
    umask(previous);
    QVERIFY2(written, qPrintable(error));

    struct stat info;
    QCOMPARE(stat(QFile::encodeName(dir).constData(), &info), 0);
    QCOMPARE(info.st_mode & 07777, mode_t(0755));
    QCOMPARE(stat(QFile::encodeName(dir + u"/verdict"_s).constData(), &info), 0);
    QCOMPARE(info.st_mode & 07777, mode_t(0644));
}

// How the greeter launcher reads it: a POSIX sh loop, no sourcing.
void VerdictTest::readsInPosixSh()
{
    QTemporaryDir tmp;
    QString error;
    QVERIFY2(sample(false).write(tmp.path(), &error), qPrintable(error));

    QProcess sh;
    sh.start(u"/bin/sh"_s,
             {u"-c"_s,
              uR"(
        reasons=0
        while IFS='=' read -r key value; do
            case $key in
            result) result=$value ;;
            greeter_sha256) sha=$value ;;
            reason) reasons=$((reasons + 1)) ;;
            esac
        done < "$1"
        printf '%s %s %s\n' "$result" "$sha" "$reasons"
    )"_s,
              u"sh"_s,
              tmp.filePath(u"verdict"_s)});
    QVERIFY(sh.waitForFinished());
    QCOMPARE(sh.readAllStandardOutput(), "fail " + QByteArray(64, 'a') + " 2\n");
}

void VerdictTest::hashesTheGreeter()
{
    QTemporaryDir tmp;
    QFile file(tmp.filePath(u"greeter"_s));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("abc");
    file.close();
    QCOMPARE(LogoutScreenPlus::sha256Hex(file.fileName()), "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    QVERIFY(LogoutScreenPlus::sha256Hex(tmp.filePath(u"missing"_s)).isEmpty());
}

void VerdictTest::discardsTheOldVerdict()
{
    QTemporaryDir tmp;
    QString error;
    QVERIFY2(LogoutScreenPlus::Verdict::discard(tmp.path(), &error), qPrintable(error));

    QVERIFY2(sample(true).write(tmp.path(), &error), qPrintable(error));
    QVERIFY2(LogoutScreenPlus::Verdict::discard(tmp.path(), &error), qPrintable(error));
    QVERIFY(!QFile::exists(tmp.filePath(u"verdict"_s)));
}

QTEST_GUILESS_MAIN(VerdictTest)

#include "verdicttest.moc"
