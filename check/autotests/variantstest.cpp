// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#include "variants.h"
#include "settings.h"

#include <KSharedConfig>
#include <QFile>
#include <QMetaEnum>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

class VariantsTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    // The check loads every layout the screen has, once with every option
    // in [Actions] on and once with every one off and no countdown, and
    // selects each action at Ctrl+Alt+Del once: read as the screen reads its
    // settings.
    void everyLayoutActionAndDefault()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        qputenv("XDG_CONFIG_HOME", QFile::encodeName(dir.path()));
        qputenv("XDG_CONFIG_DIRS", QFile::encodeName(dir.filePath(u"none"_s)));
        QFile file(dir.filePath(u"logoutscreenplusrc"_s));
        const KSharedConfig::Ptr config = KSharedConfig::openConfig(u"logoutscreenplusrc"_s);

        QMultiMap<int, bool> loaded; // layout, then whether every action was shown (or none)
        QList<int> defaults;
        for (const QByteArray &variant : LogoutScreenPlus::ScreenLoad::everyVariant()) {
            QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
            file.write(variant);
            file.close();
            config->reparseConfiguration();

            LogoutScreenPlus::Settings settings;
            QList<bool> shown;
            for (const KConfigSkeletonItem *item : settings.items()) {
                if (item->group() == u"Actions") {
                    QCOMPARE(item->property().typeId(), QMetaType::Bool);
                    shown << item->property().toBool();
                }
            }
            QVERIFY2(!shown.isEmpty() && (shown.count(true) == shown.size() || shown.count(false) == shown.size()), variant.constData());
            QCOMPARE(settings.countdown() == 0, !shown.first());
            loaded.insert(settings.layout(), shown.first());
            defaults << settings.defaultAction();
        }

        const QMetaEnum layouts = QMetaEnum::fromType<LogoutScreenPlus::Layout::Type>();
        QCOMPARE(loaded.size(), 2 * layouts.keyCount());
        for (int i = 0; i < layouts.keyCount(); ++i) {
            QVERIFY2(loaded.contains(layouts.value(i), true) && loaded.contains(layouts.value(i), false), layouts.key(i));
        }
        const QMetaEnum actions = QMetaEnum::fromType<LogoutScreenPlus::DefaultAction::Type>();
        QCOMPARE(defaults.size(), actions.keyCount());
        for (int i = 0; i < actions.keyCount(); ++i) {
            QVERIFY2(defaults.contains(actions.value(i)), actions.key(i));
        }
    }
};

QTEST_GUILESS_MAIN(VariantsTest)

#include "variantstest.moc"
