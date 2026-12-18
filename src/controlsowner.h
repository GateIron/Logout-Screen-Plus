// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QList>
#include <QObject>
#include <QPointer>
#include <QQuickItem>
#include <QVariantMap>
#include <QtQmlIntegration/qqmlintegration.h>

class QJSEngine;
class QQmlEngine;

namespace LogoutScreenPlus
{
/*
    The greeter shows one screen per monitor, all from one engine. The
    controls exist once and move to the screen in use, as on Plasma's own
    screen; every other screen is only dimmed.

    Made here, not by the first screen: a QML object stops working when the
    context it was created in goes, and a screen's context goes with its
    monitor. And they go with the last screen here, while the greeter they
    read is still there, rather than at some later point as a QML object
    would; their bindings would meet a greeter already gone.
*/
class ControlsOwner : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QQuickItem *controls READ controls NOTIFY controlsChanged)

public:
    static ControlsOwner *create(QQmlEngine *qmlEngine, QJSEngine *jsEngine);

    QQuickItem *controls() const;

    // A screen is shown.
    Q_INVOKABLE void join(QQuickItem *screen);

    // Shows the controls on screen with these properties set on them (its
    // greeter, its settings), making them first if there are none. Without
    // a platform among them, the machine's own: a screen's tests give one.
    Q_INVOKABLE void show(QQuickItem *screen, const QVariantMap &properties);

    // The screen is going. If it has the controls, returns the screen to
    // take them, after asking for its window to be activated so the keyboard
    // follows: one in the active window if there is one, else another. With
    // none left, the controls go now.
    Q_INVOKABLE QQuickItem *leave(QQuickItem *screen);

Q_SIGNALS:
    void controlsChanged();

private:
    explicit ControlsOwner(QQmlEngine *engine);
    QObject *make(QStringView type, const QVariantMap &properties);
    QVariantMap withPlatform(QVariantMap properties);

    QQmlEngine *const m_engine;
    QList<QPointer<QQuickItem>> m_screens;
    QPointer<QQuickItem> m_controls;
    QObject *m_platform = nullptr;
};
}
