// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#include "checkdebug.h"
#include "layouts.h"
#include "namescan.h"
#include "screenload.h"
#include "verdict.h"

#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QProcess>
#include <QTemporaryDir>
#include <QTextStream>

#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstring>
#include <memory>

#include <grp.h>
#include <pwd.h>
#include <sys/prctl.h>
#include <sys/resource.h>
#include <unistd.h>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

namespace
{
// Far above what loading a screen takes; a runaway one stops here.
constexpr rlim_t loadAddressSpace = rlim_t(4) << 30;
// The child's exit code when it could not become the unprivileged user.
constexpr int dropFailed = 125;

// The greeter Plasma itself starts, from its own D-Bus service file: the
// greeter's folder is a build choice of the distribution.
QString plasmaGreeter()
{
    QFile service(QStringLiteral(DBUS_SERVICE_DIR "/org.kde.LogoutPrompt.service"));
    if (!service.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return {};
    }
    while (!service.atEnd()) {
        const QString line = QString::fromUtf8(service.readLine()).trimmed();
        if (line.startsWith(u"Exec="_s)) {
            const QString program = line.mid(5).section(u' ', 0, 0, QString::SectionSkipEmpty);
            // Not some override of the service that starts it another way
            return QFileInfo(program).fileName() == u"ksmserver-logout-greeter"_s ? program : QString();
        }
    }
    return {};
}

/*
    Loads the screen in a child process run as nobody, with a home of its own
    that is thrown away afterwards: the hook runs as root, and QML is code.
    The child drops its privileges itself rather than through setpriv, so
    the check stays one binary and this process supervises the child, with
    a time limit, directly.
*/
QStringList loadAsNobody(const QString &package)
{
    const passwd *nobody = getpwnam("nobody");
    if (!nobody) {
        return {u"there is no user nobody to load the screen as"_s};
    }
    const uid_t uid = nobody->pw_uid;
    const gid_t gid = nobody->pw_gid;

    // Not under TMPDIR, which pacman's environment may point somewhere
    // nobody cannot reach.
    QTemporaryDir home(u"/tmp/logout-screen-plus-check-XXXXXX"_s);
    if (!home.isValid() || chown(QFile::encodeName(home.path()).constData(), uid, gid) != 0) {
        return {u"cannot make a home for the unprivileged load"_s};
    }

    QProcessEnvironment environment;
    environment.insert(u"PATH"_s, u"/usr/bin:/bin"_s);
    environment.insert(u"HOME"_s, home.path());
    environment.insert(u"XDG_RUNTIME_DIR"_s, home.path());
    environment.insert(u"LANG"_s, qEnvironmentVariable("LANG", u"C.UTF-8"_s));
    environment.insert(u"QML_DISABLE_DISK_CACHE"_s, u"1"_s);
    // The caller's choice of diagnostics reaches the child too.
    for (const char *name : {"QT_LOGGING_RULES", "QT_FORCE_STDERR_LOGGING"}) {
        if (qEnvironmentVariableIsSet(name)) {
            environment.insert(QString::fromLatin1(name), qEnvironmentVariable(name));
        }
    }

    QProcess child;
    child.setProgram(QCoreApplication::applicationFilePath());
    child.setArguments({u"--load-only"_s, u"--package"_s, package});
    child.setProcessEnvironment(environment);
    child.setWorkingDirectory(home.path());
    child.setUnixProcessParameters(QProcess::UnixProcessFlag::CloseFileDescriptors | QProcess::UnixProcessFlag::ResetSignalHandlers);
    const pid_t parent = getpid();
    child.setChildProcessModifier([uid, gid, parent] {
        const rlimit addressSpace{loadAddressSpace, loadAddressSpace};
        // The parent-death signal is cleared by setuid(), so it comes after,
        // followed by a check that the parent did not die before it was set.
        if (setgroups(0, nullptr) != 0 || setgid(gid) != 0 || setuid(uid) != 0 || prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0) != 0
            || prctl(PR_SET_PDEATHSIG, SIGKILL, 0, 0, 0) != 0 || getppid() != parent || setrlimit(RLIMIT_AS, &addressSpace) != 0) {
            _exit(dropFailed);
        }
    });
    child.start();
    if (!child.waitForStarted()) {
        return {u"cannot start the unprivileged load: %1"_s.arg(child.errorString())};
    }
    // The check stops at the first load that reaches its caps, so the whole
    // child needs one load's caps, and time to start and to load the rest.
    const auto loadTimeout = LogoutScreenPlus::ScreenLoad::longestLoad() + 30s;
    if (!child.waitForFinished(int(std::chrono::milliseconds(loadTimeout).count()))) {
        child.kill();
        child.waitForFinished();
        return {u"loading the screen did not finish within %1 s"_s.arg(loadTimeout.count())};
    }
    if (child.exitStatus() != QProcess::NormalExit) {
        return {u"loading the screen crashed"_s};
    }
    if (child.exitCode() == dropFailed) {
        return {u"could not become nobody to load the screen"_s};
    }
    QStringList problems = QString::fromUtf8(child.readAllStandardOutput()).split(u'\n', Qt::SkipEmptyParts);
    if (child.exitCode() != 0 && problems.isEmpty()) {
        problems << u"loading the screen failed (exit code %1)"_s.arg(child.exitCode());
    }
    // What the child said on the way, such as a missing icon theme, matters
    // only when the load failed or the check's own diagnostics are on;
    // otherwise it would fill pacman's output.
    if (!problems.isEmpty() || LSP_CHECK().isDebugEnabled()) {
        std::fputs(child.readAllStandardError().constData(), stderr);
    }
    return problems;
}
}

static bool hasOption(int argc, char *argv[], const char *option)
{
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], option) == 0) {
            return true;
        }
    }
    return false;
}

int main(int argc, char *argv[])
{
    // Only a process that loads the screen itself needs a GUI application;
    // as root this one only scans, supervises the unprivileged load and
    // records the verdict. Decided before the parser, which needs one.
    const bool loadOnly = hasOption(argc, argv, "--load-only");
    const bool loadsHere = loadOnly || (geteuid() != 0 && !hasOption(argc, argv, "--scan-only"));
    std::unique_ptr<QCoreApplication> app;
    if (loadsHere) {
        // The check never draws on a display, whoever runs it.
        qputenv("QT_QPA_PLATFORM", "offscreen");
        app = std::make_unique<QGuiApplication>(argc, argv);
    } else {
        app = std::make_unique<QCoreApplication>(argc, argv);
    }
    app->setApplicationName(u"logout-screen-plus-check"_s);
    app->setApplicationVersion(QStringLiteral(LSP_VERSION));

    QCommandLineParser parser;
    parser.setApplicationDescription(u"Checks that Logout Screen Plus still works with the installed Plasma logout greeter."_s);
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption greeterOption(u"greeter"_s, u"The greeter binary to check (default: the one Plasma starts)."_s, u"file"_s);
    const QCommandLineOption packageOption(u"package"_s,
                                           u"The shell package whose logout screen to load: an id or a folder."_s,
                                           u"package"_s,
                                           QStringLiteral(SHELL_PACKAGE_ID));
    const QCommandLineOption recordOption(u"record"_s, u"Record the verdict for the greeter launcher, and exit 0 once it is recorded."_s);
    const QCommandLineOption verdictDirOption(u"verdict-dir"_s, u"Where to record the verdict."_s, u"folder"_s, QStringLiteral(VERDICT_DIR));
    const QCommandLineOption scanOnlyOption(u"scan-only"_s, u"Only look for the names in the greeter."_s);
    const QCommandLineOption loadOnlyOption(u"load-only"_s, u"Only load the screen, in this process."_s);
    parser.addOptions({greeterOption, packageOption, recordOption, verdictDirOption, scanOnlyOption, loadOnlyOption});
    parser.process(*app);

    QTextStream out(stdout);
    QTextStream err(stderr);
    const QString package = parser.value(packageOption);
    if (parser.isSet(scanOnlyOption) && parser.isSet(loadOnlyOption)) {
        err << "--scan-only and --load-only cannot be used together\n";
        return 2;
    }

    if (parser.isSet(loadOnlyOption)) {
        qCDebug(LSP_CHECK) << "loading as uid" << getuid();
        const QStringList problems = LogoutScreenPlus::ScreenLoad::check(package, LogoutScreenPlus::ScreenLoad::everyLayout());
        for (const QString &problem : problems) {
            out << problem << '\n';
        }
        return problems.isEmpty() ? 0 : 1;
    }

    // A pass holds only for what was checked after the last change: a record
    // that fails, crashes or is killed from here on leaves no verdict, and the
    // launcher then starts Plasma's own screen.
    if (parser.isSet(recordOption)) {
        QString error;
        if (!LogoutScreenPlus::Verdict::discard(parser.value(verdictDirOption), &error)) {
            err << "Cannot remove the old verdict: " << error << '\n';
            return 2;
        }
    }

    LogoutScreenPlus::Verdict verdict;
    verdict.greeter = parser.isSet(greeterOption) ? parser.value(greeterOption) : plasmaGreeter();
    verdict.version = app->applicationVersion();
    verdict.checked = QDateTime::currentDateTimeUtc();
    if (verdict.greeter.isEmpty()) {
        verdict.reasons << u"cannot find Plasma's logout greeter"_s;
    } else {
        verdict.greeterSha256 = LogoutScreenPlus::sha256Hex(verdict.greeter);
        const LogoutScreenPlus::NameScan::Result scan = LogoutScreenPlus::NameScan::scan(verdict.greeter);
        if (!scan.error.isEmpty()) {
            verdict.reasons << u"cannot read %1: %2"_s.arg(verdict.greeter, scan.error);
        }
        for (const QString &name : scan.missing) {
            verdict.reasons << u"the greeter no longer has %1"_s.arg(name);
        }
    }
    if (!parser.isSet(scanOnlyOption)) {
        verdict.reasons << (geteuid() == 0 ? loadAsNobody(package) : LogoutScreenPlus::ScreenLoad::check(package, LogoutScreenPlus::ScreenLoad::everyLayout()));
    }
    verdict.pass = verdict.reasons.isEmpty();

    if (verdict.pass) {
        out << "Logout Screen Plus works with this Plasma.\n";
    } else {
        out << "Logout Screen Plus does not work with this Plasma; Plasma's own logout screen will be used:\n";
        for (const QString &reason : std::as_const(verdict.reasons)) {
            out << "  " << reason << '\n';
        }
    }

    if (parser.isSet(recordOption)) {
        QString error;
        if (!verdict.write(parser.value(verdictDirOption), &error)) {
            err << "Cannot record the verdict: " << error << '\n';
            return 2;
        }
        return 0;
    }
    return verdict.pass ? 0 : 1;
}
