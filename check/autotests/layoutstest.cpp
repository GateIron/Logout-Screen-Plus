// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#include "layouts.h"

#include <QMetaEnum>
#include <QTest>

using namespace Qt::StringLiterals;

class LayoutsTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    // The check loads every layout the screen has, each once.
    void everyLayoutOnce()
    {
        const QMetaEnum layouts = QMetaEnum::fromType<LogoutScreenPlus::Layout::Type>();
        const QList<QVariantMap> variants = LogoutScreenPlus::ScreenLoad::everyLayout();
        QCOMPARE(variants.size(), layouts.keyCount());
        for (int i = 0; i < layouts.keyCount(); ++i) {
            QVERIFY2(variants.contains(QVariantMap{{u"layout"_s, layouts.value(i)}}), layouts.key(i));
        }
    }
};

QTEST_GUILESS_MAIN(LayoutsTest)

#include "layoutstest.moc"
