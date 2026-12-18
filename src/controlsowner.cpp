// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#include "controlsowner.h"

#include <QQmlComponent>
#include <QQmlEngine>
#include <QQmlProperty>
#include <QQuickWindow>

using namespace Qt::StringLiterals;

namespace LogoutScreenPlus
{
ControlsOwner::ControlsOwner(QQmlEngine *engine)
    : m_engine(engine)
{
}

ControlsOwner *ControlsOwner::create(QQmlEngine *qmlEngine, QJSEngine *jsEngine)
{
    Q_UNUSED(jsEngine)
    return new ControlsOwner(qmlEngine);
}

QQuickItem *ControlsOwner::controls() const
{
    return m_controls;
}

// In the engine's root context, which outlives every screen.
QObject *ControlsOwner::make(QStringView type, const QVariantMap &properties)
{
    QQmlComponent component(m_engine);
    component.loadFromModule(u"com.gateiron.logoutscreenplus", type);
    QObject *object = component.createWithInitialProperties(properties, m_engine->rootContext());
    if (!object) {
        qWarning().noquote() << component.errorString();
        return nullptr;
    }
    object->setParent(this);
    return object;
}

QVariantMap ControlsOwner::withPlatform(QVariantMap properties)
{
    if (!properties.value(u"platform"_s).value<QObject *>()) {
        if (!m_platform) {
            m_platform = make(u"Platform", {});
        }
        properties.insert(u"platform"_s, QVariant::fromValue(m_platform));
    }
    return properties;
}

void ControlsOwner::join(QQuickItem *screen)
{
    m_screens.append(screen);
}

void ControlsOwner::show(QQuickItem *screen, const QVariantMap &screenProperties)
{
    const QVariantMap properties = withPlatform(screenProperties);
    if (!m_controls) {
        m_controls = qobject_cast<QQuickItem *>(make(u"Controls", properties));
        if (!m_controls) {
            return;
        }
        Q_EMIT controlsChanged();
    } else if (m_controls->parentItem() != screen) {
        for (auto it = properties.cbegin(); it != properties.cend(); ++it) {
            // setProperty() would add a property of that name, unseen, to a misspelling.
            if (!QQmlProperty::write(m_controls, it.key(), it.value())) {
                qWarning() << "Controls have no property" << it.key();
            }
        }
    }
    m_controls->setParentItem(screen);
    m_controls->forceActiveFocus();
}

QQuickItem *ControlsOwner::leave(QQuickItem *screen)
{
    m_screens.removeAll(screen);
    m_screens.removeAll(nullptr);
    if (!m_controls || m_controls->parentItem() != screen) {
        return nullptr;
    }
    if (m_screens.isEmpty()) {
        delete m_controls;
        Q_EMIT controlsChanged();
        return nullptr;
    }
    QQuickItem *next = m_screens.constFirst();
    for (QQuickItem *candidate : std::as_const(m_screens)) {
        if (candidate->window() && candidate->window()->isActive()) {
            next = candidate;
            break;
        }
    }
    if (next->window()) {
        next->window()->requestActivate();
    }
    return next;
}
}
