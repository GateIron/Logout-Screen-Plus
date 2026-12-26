// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#include "inhibitors.h"

#include "login1.h"

#include <QDBusConnection>
#include <QDBusMetaType>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>

#include <unistd.h>

using namespace Qt::StringLiterals;

namespace LogoutScreenPlus
{
QDBusArgument &operator<<(QDBusArgument &argument, const Inhibitor &inhibitor)
{
    argument.beginStructure();
    argument << inhibitor.what << inhibitor.who << inhibitor.why << inhibitor.mode << inhibitor.uid << inhibitor.pid;
    argument.endStructure();
    return argument;
}

const QDBusArgument &operator>>(const QDBusArgument &argument, Inhibitor &inhibitor)
{
    argument.beginStructure();
    argument >> inhibitor.what >> inhibitor.who >> inhibitor.why >> inhibitor.mode >> inhibitor.uid >> inhibitor.pid;
    argument.endStructure();
    return argument;
}

// Whether logind refuses this session what the lock names while it is held.
// Not by its mode alone: logind holds a block-weak lock against everyone
// but the user who took it.
static bool blocksUs(const Inhibitor &inhibitor)
{
    return inhibitor.mode == u"block" || (inhibitor.mode == u"block-weak" && inhibitor.uid != getuid());
}

Inhibitors::Inhibitors(QObject *parent)
    : QObject(parent)
{
    qDBusRegisterMetaType<Inhibitor>();
    qDBusRegisterMetaType<QList<Inhibitor>>();
    // Each lock taken or released changes NCurrentInhibitors; BlockInhibited
    // changes only when the last holder of an operation goes, not one of two.
    QDBusConnection::systemBus().connect(Login1::service,
                                         Login1::path,
                                         u"org.freedesktop.DBus.Properties"_s,
                                         u"PropertiesChanged"_s,
                                         {Login1::interface},
                                         QString(),
                                         this,
                                         SLOT(update()));
    update();
}

QVariantList Inhibitors::shutdown() const
{
    return m_shutdown;
}

QVariantList Inhibitors::sleep() const
{
    return m_sleep;
}

// logind answers in the order it is asked, so the last answer is the latest list.
void Inhibitors::update()
{
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(Login1::call(u"ListInhibitors"_s)), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *watcher) {
        watcher->deleteLater();
        const QDBusPendingReply<QList<Inhibitor>> reply = *watcher;
        if (!reply.isValid()) {
            return;
        }
        QVariantList shutdown;
        QVariantList sleep;
        for (const Inhibitor &inhibitor : reply.value()) {
            if (!blocksUs(inhibitor)) {
                continue;
            }
            const QVariantMap holder{{u"who"_s, inhibitor.who}, {u"why"_s, inhibitor.why}};
            // Once each, though a program may hold several locks.
            const QStringList what = inhibitor.what.split(u':');
            if (what.contains(u"shutdown") && !shutdown.contains(holder)) {
                shutdown.append(holder);
            }
            if (what.contains(u"sleep") && !sleep.contains(holder)) {
                sleep.append(holder);
            }
        }
        if (shutdown != m_shutdown || sleep != m_sleep) {
            m_shutdown = shutdown;
            m_sleep = sleep;
            Q_EMIT changed();
        }
    });
}
}
