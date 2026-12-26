// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

// Renders the screen in every layout at one of the sizes in LSP-2902's
// matrix, offscreen, against the fake greeter, and fails on anything cut
// short, off the screen, or two groups of controls overlapping. With
// --sheet, lays one layout's renders out as a labelled contact sheet.

#include "fakegreeter.h"
#include "testgreeter.h"

#include "greeterinterface.h"

#include <KLocalizedQmlContext>

#include <QCommandLineParser>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPainter>
#include <QProcess>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickView>
#include <QScreen>
#include <QTemporaryDir>
#include <QTimer>

#include <cstdio>

using namespace Qt::StringLiterals;
using namespace LogoutScreenPlus;

namespace
{
// The value the greeter's sdtype takes for this ShutdownType key.
constexpr int shutdownType(std::string_view key)
{
    for (const auto &mapKey : GreeterInterface::Context::mapKeys) {
        if (mapKey.map == "ShutdownType" && mapKey.key == key) {
            return mapKey.value;
        }
    }
    return 0;
}

struct Screen {
    int width;
    int height;
};

struct Case {
    const char *label;
    QList<Screen> screens;
    qreal scale = 1;
    int fontPoints = 10;
    int sdtype = shutdownType("ShutdownTypeDefault");
    bool tools = true;
    bool canSwitchUser = true;
    bool canHibernate = true;
    bool uefi = true;
    bool updatePending = false;
    bool firmwareNext = false;
    int otherUsers = 0;
    // Programs holding off a shutdown through logind.
    int shutdownHolders = 0;
    // As in a right-to-left language; the words stay English.
    bool rightToLeft = false;
};

const QList<Case> cases{
    {.label = "960x600", .screens = {{960, 600}}},
    {.label = "1280x720", .screens = {{1280, 720}}},
    {.label = "1366x768", .screens = {{1366, 768}}},
    {.label = "1920x1080 at 100%", .screens = {{1920, 1080}}},
    {.label = "1920x1080 at 125%", .screens = {{1920, 1080}}, .scale = 1.25},
    {.label = "1920x1080 at 150%", .screens = {{1920, 1080}}, .scale = 1.5},
    {.label = "2560x1440", .screens = {{2560, 1440}}},
    {.label = "3840x2160 at 200%", .screens = {{3840, 2160}}, .scale = 2},
    {.label = "2560x1080", .screens = {{2560, 1080}}},
    {.label = "3440x1440", .screens = {{3440, 1440}}},
    {.label = "3840x1024", .screens = {{3840, 1024}}},
    {.label = "3840x1080", .screens = {{3840, 1080}}},
    {.label = "5120x1440", .screens = {{5120, 1440}}},
    {.label = "1080x1920 portrait", .screens = {{1080, 1920}}},
    {.label = "Large font (14 pt), 1920x1080", .screens = {{1920, 1080}}, .fontPoints = 14},
    {.label = "Two monitors, 2560x1440 + 1920x1080", .screens = {{2560, 1440}, {1920, 1080}}},
    {.label = "From the launcher's Restart, 1920x1080", .screens = {{1920, 1080}}, .sdtype = shutdownType("ShutdownTypeReboot")},
    {.label = "Other users signed in, 1920x1080", .screens = {{1920, 1080}}, .otherUsers = 2},
    {.label = "Update pending, 1920x1080", .screens = {{1920, 1080}}, .updatePending = true},
    {.label = "Without Change Password and System Monitor, 1920x1080", .screens = {{1920, 1080}}, .tools = false},
    {.label = "No switching, Hibernate or UEFI (a VM), 1366x768",
     .screens = {{1366, 768}},
     .tools = false,
     .canSwitchUser = false,
     .canHibernate = false,
     .uefi = false},
    {.label = "Firmware settings next, with other users signed in, 1366x768", .screens = {{1366, 768}}, .firmwareNext = true, .otherUsers = 2},
    // As much as the screen ever shows, on the shortest common screens.
    {.label = "Everything at once, 1280x800", .screens = {{1280, 800}}, .updatePending = true, .firmwareNext = true, .otherUsers = 2},
    {.label = "Everything at once, 1600x900", .screens = {{1600, 900}}, .updatePending = true, .firmwareNext = true, .otherUsers = 2},
    {.label = "Held off, from the launcher's Shut Down, 1920x1080",
     .screens = {{1920, 1080}},
     .sdtype = shutdownType("ShutdownTypeHalt"),
     .shutdownHolders = 1},
    {.label = "Everything at once, held off, 1280x800",
     .screens = {{1280, 800}},
     .sdtype = shutdownType("ShutdownTypeHalt"),
     .updatePending = true,
     .firmwareNext = true,
     .otherUsers = 2,
     .shutdownHolders = 1},
    {.label = "Right to left, 1920x1080", .screens = {{1920, 1080}}, .rightToLeft = true},
    {.label = "Right to left, everything at once, 1366x768",
     .screens = {{1366, 768}},
     .updatePending = true,
     .firmwareNext = true,
     .otherUsers = 2,
     .rightToLeft = true},
};

// The layouts, as the Layout setting numbers them.
const QStringList layouts{u"WindowsInspired"_s, u"SideBySide"_s, u"CachyOSInspired"_s};

QStringList *qmlProblems = nullptr;
QtMessageHandler previousHandler = nullptr;

void collectQmlMessages(QtMsgType type, const QMessageLogContext &context, const QString &message)
{
    const QByteArrayView category(context.category ? context.category : "");
    if (qmlProblems && type != QtDebugMsg && type != QtInfoMsg && (category == "qml" || category == "js")) {
        qmlProblems->append(message);
    }
    previousHandler(type, context, message);
}

void settle(int milliseconds)
{
    QEventLoop loop;
    QTimer::singleShot(milliseconds, &loop, &QEventLoop::quit);
    loop.exec();
}

QString describe(const QQuickItem *item)
{
    const QVariant text = item->property("text");
    return u"%1 %2"_s.arg(QString::fromUtf8(item->metaObject()->className()), text.isValid() ? u"\"%1\""_s.arg(text.toString()) : item->objectName());
}

// A text's words do not fit the text, or the text spills out of its button.
void inspectText(const QQuickItem *root, const QQuickItem *item, QStringList &problems)
{
    if (item->property("contentWidth").toReal() > item->width() + 0.5 || item->property("contentHeight").toReal() > item->height() + 0.5) {
        problems << u"does not fit: %1"_s.arg(describe(item));
    }
    for (const QQuickItem *parent = item->parentItem(); parent && parent != root; parent = parent->parentItem()) {
        if (parent->inherits("QQuickAbstractButton")) {
            const QRectF text = item->mapRectToItem(root, item->boundingRect());
            const QRectF button = parent->mapRectToItem(root, parent->boundingRect()).adjusted(-0.5, -0.5, 0.5, 0.5);
            if (!button.contains(text)) {
                problems << u"spills out of its button: %1"_s.arg(describe(item));
            }
            return;
        }
    }
}

// What a glance at a thumbnail can miss: a label cut short or spilling out,
// anything off the screen, two groups of controls on top of each other.
void inspect(const QQuickItem *root, const QQuickItem *item, QList<const QQuickItem *> &groups, QStringList &problems)
{
    if (!item->isVisible() || item->opacity() == 0) {
        return;
    }
    if (item->property("truncated").toBool()) {
        problems << u"cut short: %1"_s.arg(describe(item));
    }
    if (item->inherits("QQuickText")) {
        inspectText(root, item, problems);
    }
    if (item->objectName() == u"group") {
        groups << item;
    }
    if (item != root && item->width() > 0 && item->height() > 0) {
        const QRectF rect = item->mapRectToItem(root, item->boundingRect());
        if (!QRectF(-0.5, -0.5, root->width() + 1, root->height() + 1).contains(rect)) {
            problems << u"off the screen: %1 at %2,%3 %4x%5"_s.arg(describe(item))
                            .arg(qRound(rect.x()))
                            .arg(qRound(rect.y()))
                            .arg(qRound(rect.width()))
                            .arg(qRound(rect.height()));
        }
    }
    for (const QQuickItem *child : item->childItems()) {
        inspect(root, child, groups, problems);
    }
}

QStringList inspect(const QQuickItem *root)
{
    QList<const QQuickItem *> groups;
    QStringList problems;
    inspect(root, root, groups, problems);
    for (qsizetype i = 0; i < groups.size(); ++i) {
        for (qsizetype j = i + 1; j < groups.size(); ++j) {
            if (groups[i]->mapRectToItem(root, groups[i]->boundingRect()).intersects(groups[j]->mapRectToItem(root, groups[j]->boundingRect()))) {
                problems << u"groups overlap"_s;
            }
        }
    }
    return problems;
}

// The screen over the desktop it covers, as the greeter shows it.
QImage composite(const QImage &screen, const QString &wallpaper)
{
    QImage out(screen.size(), QImage::Format_RGB32);
    out.fill(QColor(0x2d, 0x31, 0x36));
    QPainter painter(&out);
    const QImage background(wallpaper);
    if (!background.isNull()) {
        const QImage scaled = background.scaled(out.size(), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
        painter.drawImage((out.width() - scaled.width()) / 2, (out.height() - scaled.height()) / 2, scaled);
    }
    painter.drawImage(0, 0, screen);
    return out;
}

int render(const Case &theCase, int number, const QString &outDir, const QString &wallpaper, const QString &screenUrl, const QString &platformUrl)
{
    QQmlEngine engine;
    engine.setOutputWarningsToStandardError(true);
    KLocalization::setupLocalizedContext(&engine);

    QStringList problems;
    qmlProblems = &problems;
    previousHandler = qInstallMessageHandler(collectQmlMessages);
    QObject::connect(&engine, &QQmlEngine::warnings, &engine, [&problems](const QList<QQmlError> &warnings) {
        for (const QQmlError &warning : warnings) {
            problems << warning.toString();
        }
    });

    QQmlComponent platformComponent(&engine, QUrl::fromLocalFile(platformUrl));
    const auto screens = QGuiApplication::screens();
    if (screens.size() != theCase.screens.size()) {
        std::fprintf(stderr, "offscreen gave %d screens, the case has %d\n", int(screens.size()), int(theCase.screens.size()));
        return 2;
    }

    for (int layout = 0; layout < layouts.size(); ++layout) {
        FakeGreeter::supply(engine.rootContext(), {theCase.sdtype, true});
        QQmlContext *context = engine.rootContext();
        TestGreeter::setValue(context, "softwareUpdatePending", theCase.updatePending);
        TestGreeter::setValue(context, "rebootToFirmwareSetup", theCase.firmwareNext);
        TestGreeter::setValue(context, "rebootToBootLoaderMenu", false);
        TestGreeter::setValue(context, "rebootToBootLoaderEntry", QString());
        TestGreeter::setValue(context, "isUefi", theCase.uefi);
        TestGreeter::setMapValue(context, "spdMethods", "HibernateState", theCase.canHibernate);

        const QVariantList holders(theCase.shutdownHolders, QVariantMap{{u"who"_s, u"SaferUpdate"_s}, {u"why"_s, u"Installing updates"_s}});
        std::unique_ptr<QObject> platform(platformComponent.createWithInitialProperties({
            {u"canSwitchUser"_s, theCase.canSwitchUser},
            {u"otherUsers"_s, theCase.otherUsers},
            {u"shutdownHolders"_s, holders},
        }));
        if (!platform) {
            std::fprintf(stderr, "%s\n", qPrintable(platformComponent.errorString()));
            return 2;
        }

        QList<QImage> images;
        std::vector<std::unique_ptr<QQuickView>> views;
        for (qsizetype n = 0; n < theCase.screens.size(); ++n) {
            auto view = std::make_unique<QQuickView>(&engine, nullptr);
            view->setScreen(screens[n]);
            view->setColor(Qt::transparent);
            view->setResizeMode(QQuickView::SizeRootObjectToView);
            view->setInitialProperties({{u"layout"_s, layout}, {u"platform"_s, QVariant::fromValue(platform.get())}});
            view->setSource(QUrl(screenUrl));
            view->setGeometry(screens[n]->geometry());
            view->show();
            views.push_back(std::move(view));
        }
        settle(500);
        for (const auto &view : views) {
            if (!view->rootObject()) {
                problems << u"the screen did not load"_s;
                continue;
            }
            for (const QString &problem : inspect(view->rootObject())) {
                problems << u"%1: %2"_s.arg(layouts[layout], problem);
            }
            images << view->grabWindow();
        }
        views.clear();
        engine.clearComponentCache();

        if (images.isEmpty()) {
            continue;
        }
        int width = 0;
        int height = 0;
        for (const QImage &image : std::as_const(images)) {
            width += image.width();
            height = std::max(height, image.height());
        }
        // Side by side, tops aligned, as two monitors stand on a desk.
        QImage out(width, height, QImage::Format_RGB32);
        out.fill(QColor(0x30, 0x30, 0x30));
        QPainter painter(&out);
        int x = 0;
        for (const QImage &image : std::as_const(images)) {
            painter.drawImage(x, 0, composite(image, wallpaper));
            x += image.width();
        }
        painter.end();
        QDir().mkpath(QDir(outDir).filePath(layouts[layout]));
        out.save(QDir(outDir).filePath(u"%1/%2.png"_s.arg(layouts[layout]).arg(number, 2, 10, QLatin1Char('0'))));
    }

    qInstallMessageHandler(previousHandler);
    qmlProblems = nullptr;
    problems.removeDuplicates();
    for (const QString &problem : std::as_const(problems)) {
        std::fprintf(stderr, "%s: %s\n", theCase.label, qPrintable(problem));
    }
    return problems.isEmpty() ? 0 : 1;
}

int sheet(const QString &layout, const QString &title, const QString &inDir, const QString &outFile)
{
    constexpr int cellWidth = 960;
    constexpr int cellHeight = 600;
    constexpr int labelHeight = 44;
    constexpr int pad = 24;
    constexpr int columns = 4;
    constexpr int top = 100;
    const int rows = (int(cases.size()) + columns - 1) / columns;

    QImage out(pad + columns * (cellWidth + pad), top + rows * (cellHeight + labelHeight + pad) + pad, QImage::Format_RGB32);
    out.fill(QColor(0xf4, 0xf4, 0xf4));
    QPainter painter(&out);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    painter.setPen(QColor(0x20, 0x20, 0x20));
    painter.setFont(QFont(u"Noto Sans"_s, 30, QFont::Bold));
    painter.drawText(QRect(pad, 20, out.width() - 2 * pad, 60), Qt::AlignLeft | Qt::AlignVCenter, title);
    painter.setFont(QFont(u"Noto Sans"_s, 18, QFont::Bold));
    for (int i = 0; i < cases.size(); ++i) {
        const QImage image(QDir(inDir).filePath(u"%1/%2.png"_s.arg(layout).arg(i + 1, 2, 10, QLatin1Char('0'))));
        if (image.isNull()) {
            std::fprintf(stderr, "missing render %d of %s\n", i + 1, qPrintable(layout));
            return 1;
        }
        const int x = pad + (i % columns) * (cellWidth + pad);
        const int y = top + (i / columns) * (cellHeight + labelHeight + pad);
        painter.drawText(QRect(x, y, cellWidth, labelHeight), Qt::AlignLeft | Qt::AlignVCenter, u"%1. %2"_s.arg(i + 1).arg(QString::fromUtf8(cases[i].label)));
        const QImage scaled = image.scaled(cellWidth, cellHeight, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        painter.drawImage(x + (cellWidth - scaled.width()) / 2, y + labelHeight + (cellHeight - scaled.height()) / 2, scaled);
    }
    painter.end();
    return out.save(outFile) ? 0 : 1;
}

// The offscreen platform takes its screens, in device pixels, from a file;
// Qt's scale factor then does what display scaling does.
QString offscreenConfig(const Case &theCase, const QTemporaryDir &dir)
{
    QJsonArray screens;
    int x = 0;
    for (const Screen &screen : theCase.screens) {
        screens.append(QJsonObject{{u"name"_s, u"Screen%1"_s.arg(screens.size())},
                                   {u"x"_s, x},
                                   {u"y"_s, 0},
                                   {u"width"_s, screen.width},
                                   {u"height"_s, screen.height},
                                   {u"logicalDpi"_s, 96},
                                   {u"logicalBaseDpi"_s, 96}});
        x += screen.width;
    }
    const QString path = dir.filePath(u"screens.json"_s);
    QFile file(path);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(QJsonDocument(QJsonObject{{u"screens"_s, screens}}).toJson());
    }
    return path;
}

// The settings the case needs, and Plasma's defaults for the look, so a
// render does not take this machine's theme or font.
void writeSettings(const Case &theCase, const QTemporaryDir &dir)
{
    QFile settings(dir.filePath(u"logoutscreenplusrc"_s));
    if (settings.open(QIODevice::WriteOnly)) {
        settings.write(theCase.tools ? "[Actions]\nShowChangePassword=true\nShowSystemMonitor=true\n" : "");
    }
    QFile globals(dir.filePath(u"kdeglobals"_s));
    if (globals.open(QIODevice::WriteOnly)) {
        globals.write(u"[General]\nfont=Noto Sans,%1,-1,5,400,0,0,0,0,0,0,0,0,0,0,1\n[Icons]\nTheme=breeze\n"_s.arg(theCase.fontPoints).toUtf8());
    }
}
}

int main(int argc, char *argv[])
{
    // Parsed before the application exists: the offscreen screens and the
    // scale are read from the environment when it starts.
    QStringList arguments;
    for (int i = 0; i < argc; ++i) {
        arguments << QString::fromLocal8Bit(argv[i]);
    }
    QCommandLineParser parser;
    const QCommandLineOption caseOption(u"case"_s, u"The case to render, from 1."_s, u"number"_s);
    const QCommandLineOption outOption(u"out"_s, u"Where the renders go, or the contact sheet's file."_s, u"path"_s);
    const QCommandLineOption wallpaperOption(u"wallpaper"_s, u"An image to show behind the screen."_s, u"file"_s);
    const QCommandLineOption sheetOption(u"sheet"_s, u"Lay out the renders of this layout as a contact sheet."_s, u"layout"_s);
    const QCommandLineOption titleOption(u"title"_s, u"The contact sheet's title."_s, u"text"_s);
    const QCommandLineOption rendersOption(u"renders"_s, u"Where the renders for the contact sheet are."_s, u"folder"_s);
    parser.addOptions({caseOption, outOption, wallpaperOption, sheetOption, titleOption, rendersOption});
    parser.parse(arguments);

    if (parser.isSet(sheetOption)) {
        QGuiApplication app(argc, argv);
        return sheet(parser.value(sheetOption), parser.value(titleOption), parser.value(rendersOption), parser.value(outOption));
    }

    // Every case, each in a process of its own.
    if (!parser.isSet(caseOption)) {
        int failed = 0;
        for (int number = 1; number <= cases.size(); ++number) {
            QStringList childArguments{u"--case"_s, QString::number(number), u"--out"_s, parser.value(outOption)};
            if (parser.isSet(wallpaperOption)) {
                childArguments << u"--wallpaper"_s << parser.value(wallpaperOption);
            }
            std::printf("%d. %s\n", number, cases[number - 1].label);
            std::fflush(stdout);
            QProcess child;
            child.setProcessChannelMode(QProcess::ForwardedChannels);
            child.start(QString::fromLocal8Bit(argv[0]), childArguments);
            if (!child.waitForFinished(120000) || child.exitStatus() != QProcess::NormalExit || child.exitCode() != 0) {
                ++failed;
            }
        }
        return failed == 0 ? 0 : 1;
    }

    const int number = parser.value(caseOption).toInt();
    if (number < 1 || number > cases.size()) {
        std::fprintf(stderr, "--case takes 1 to %d\n", int(cases.size()));
        return 2;
    }
    const Case &theCase = cases[number - 1];

    QTemporaryDir dir;
    qputenv("QT_QPA_PLATFORM", QByteArray("offscreen:configfile=" + QFile::encodeName(offscreenConfig(theCase, dir))));
    qputenv("QT_SCALE_FACTOR", QByteArray::number(theCase.scale));
    qputenv("XDG_CONFIG_HOME", QFile::encodeName(dir.path()));
    // Plasma's platform theme and style, as the greeter runs in a Plasma session.
    qputenv("QT_QPA_PLATFORMTHEME", "kde");
    qputenv("QT_QUICK_CONTROLS_STYLE", "org.kde.desktop");
    qputenv("DBUS_SESSION_BUS_ADDRESS", "unix:path=/nonexistent");
    for (const char *variable : {"QT_SCREEN_SCALE_FACTORS", "QT_AUTO_SCREEN_SCALE_FACTOR", "WAYLAND_DISPLAY", "DISPLAY"}) {
        qunsetenv(variable);
    }
    writeSettings(theCase, dir);

    QGuiApplication app(argc, argv);
    if (theCase.rightToLeft) {
        QGuiApplication::setLayoutDirection(Qt::RightToLeft);
    }
    return render(theCase,
                  number,
                  parser.value(outOption),
                  parser.value(wallpaperOption),
                  QUrl::fromLocalFile(QFile::decodeName(SCREEN_FILE)).toString(),
                  QFile::decodeName(PLATFORM_FILE));
}
