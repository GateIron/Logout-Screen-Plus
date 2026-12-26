// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "logoutscreenplus_export.h"

#include <QDBusArgument>
#include <QObject>
#include <QVariantList>
#include <QtQmlIntegration/qqmlintegration.h>

namespace LogoutScreenPlus
{
// A lock as logind's ListInhibitors gives it.
struct Inhibitor {
    QString what; // operations, colon-separated: "shutdown:sleep"
    QString who;
    QString why;
    QString mode; // "block", "block-weak" or "delay"
    uint uid = 0;
    uint pid = 0;
};

LOGOUTSCREENPLUS_EXPORT QDBusArgument &operator<<(QDBusArgument &argument, const Inhibitor &inhibitor);
LOGOUTSCREENPLUS_EXPORT const QDBusArgument &operator>>(const QDBusArgument &argument, Inhibitor &inhibitor);

// The programs holding off a shutdown or restart, or sleep, through logind,
// for as long as they do: each as {who, why}, the program's name for itself
// and what it is doing.
class LOGOUTSCREENPLUS_EXPORT Inhibitors : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QVariantList shutdown READ shutdown NOTIFY changed)
    Q_PROPERTY(QVariantList sleep READ sleep NOTIFY changed)

public:
    explicit Inhibitors(QObject *parent = nullptr);

    QVariantList shutdown() const;
    QVariantList sleep() const;

Q_SIGNALS:
    void changed();

private Q_SLOTS:
    void update();

private:
    QVariantList m_shutdown;
    QVariantList m_sleep;
};
}
