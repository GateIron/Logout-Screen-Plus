// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#include "screenload.h"
#include "checkdebug.h"
#include "fakegreeter.h"

#include <KLocalizedQmlContext>
#include <KPackage/Package>
#include <KPackage/PackageLoader>
#include <PlasmaQuick/PlasmaQuick>

#include <QCoreApplication>
#include <QDeadlineTimer>
#include <QDir>
#include <QEventLoop>
#include <QFileInfo>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQmlIncubationController>
#include <QQuickItem>
#include <QQuickView>
#include <QTimer>

#include <chrono>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

namespace LogoutScreenPlus::ScreenLoad
{
// Generous caps; on a working machine each wait ends in milliseconds.
constexpr auto frameLimit = 10s;
constexpr auto incubationLimit = 10s;

// console.warn() and console.error() reach the message handler, not
// QQmlEngine::warnings.
static QStringList *consoleProblems = nullptr;
static QtMessageHandler previousHandler = nullptr;

static void collectConsole(QtMsgType type, const QMessageLogContext &context, const QString &message)
{
    const QByteArrayView category(context.category ? context.category : "");
    if (consoleProblems && type != QtDebugMsg && type != QtInfoMsg && (category == "qml" || category == "js")) {
        consoleProblems->append(message);
    }
    previousHandler(type, context, message);
}

// What one load found, and whether it stopped at one of the caps above.
struct Load {
    QStringList problems;
    bool capped = false;
};

static Load loadOnce(QQmlEngine *engine, const QUrl &url, const FakeGreeter::State &state, const QVariantMap &variant)
{
    bool capped = false;
    QStringList problems;
    const auto connection = QObject::connect(engine, &QQmlEngine::warnings, engine, [&problems](const QList<QQmlError> &warnings) {
        for (const QQmlError &warning : warnings) {
            problems << warning.toString();
        }
    });

    QQuickView view(engine, nullptr);
    view.setColor(Qt::transparent);
    view.setResizeMode(QQuickView::SizeRootObjectToView);
    view.setGeometry(0, 0, 1280, 800);
    FakeGreeter::supply(view.rootContext(), state);
    view.setInitialProperties(variant);
    view.setSource(url);
    for (const QQmlError &error : view.errors()) {
        problems << error.toString();
    }
    if (view.status() == QQuickView::Ready && view.rootObject()) {
        for (const QString &signal : FakeGreeter::missingSignals(view.rootObject())) {
            problems << u"%1: the screen has no signal %2"_s.arg(url.toString(), signal);
        }
        // Loaded, drawn once, and everything the screen creates
        // asynchronously created. Code that runs later, on a timer, is for
        // the screen's own Qt Quick tests (LSP-2903).
        QEventLoop frame;
        bool drawn = false;
        QObject::connect(&view, &QQuickWindow::frameSwapped, &frame, [&] {
            drawn = true;
            frame.quit();
        });
        QTimer::singleShot(frameLimit, &frame, &QEventLoop::quit);
        view.show();
        if (!drawn) {
            frame.exec();
        }
        if (!drawn) {
            problems << u"%1: the screen drew nothing within %2 s"_s.arg(url.toString()).arg(frameLimit.count());
            capped = true;
        }
        QQmlIncubationController *incubation = engine->incubationController();
        const QDeadlineTimer deadline(incubationLimit);
        while (incubation && incubation->incubatingObjectCount() > 0 && !deadline.hasExpired()) {
            QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
        }
        if (incubation && incubation->incubatingObjectCount() > 0) {
            problems << u"%1: the screen was still creating objects after %2 s"_s.arg(url.toString()).arg(incubationLimit.count());
            capped = true;
        }
        QCoreApplication::processEvents();
    } else if (problems.isEmpty()) {
        problems << u"%1: the screen did not load"_s.arg(url.toString());
    }

    QObject::disconnect(connection);
    return {problems, capped};
}

std::chrono::seconds longestLoad()
{
    return frameLimit + incubationLimit;
}

QStringList check(const QString &package, const QList<QVariantMap> &variants)
{
    // KPackage takes a folder only as an absolute path.
    const QFileInfo folder(package);
    const KPackage::Package pkg = KPackage::PackageLoader::self()->loadPackage(u"Plasma/Shell"_s, folder.isDir() ? folder.absoluteFilePath() : package);
    if (!pkg.isValid()) {
        return {u"%1 is not a Plasma/Shell package"_s.arg(package)};
    }
    // filePath() also looks in the fallback package: Plasma's own screen
    // there must not pass for this package's.
    const QString screen = pkg.filePath("logoutmainscript");
    const QString root = QDir(pkg.path()).canonicalPath() + u'/';
    if (screen.isEmpty() || !QFileInfo(screen).canonicalFilePath().startsWith(root)) {
        return {u"%1 has no logout screen of its own"_s.arg(pkg.path())};
    }
    const QUrl url = QUrl::fromLocalFile(screen);
    qCDebug(LSP_CHECK) << "loading" << url;

    const std::shared_ptr<QQmlEngine> engine = PlasmaQuick::globalEngine();
    static const bool engineReady = [&engine] {
        engine->setOutputWarningsToStandardError(false);
        KLocalization::setupLocalizedContext(engine.get());
        return true;
    }();
    Q_UNUSED(engineReady)

    QStringList problems;
    consoleProblems = &problems;
    previousHandler = qInstallMessageHandler(collectConsole);
    // A load that reaches a cap fails the check already; the next ones would
    // most likely wait as long.
    bool capped = false;
    for (const QVariantMap &variant : variants) {
        for (const FakeGreeter::State &state : FakeGreeter::statesToCheck()) {
            const Load load = loadOnce(engine.get(), url, state, variant);
            problems << load.problems;
            engine->clearComponentCache();
            capped = load.capped;
            if (capped) {
                break;
            }
        }
        if (capped) {
            break;
        }
    }
    qInstallMessageHandler(previousHandler);
    consoleProblems = nullptr;

    problems.removeDuplicates();
    return problems;
}
}
