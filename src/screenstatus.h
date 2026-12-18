// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "logoutscreenplus_export.h"
#include "screenchoice.h"

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

namespace LogoutScreenPlus
{
// The choice of screen as the settings page shows it, for this session.
class LOGOUTSCREENPLUS_EXPORT ScreenStatus : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("The settings page owns it")
    Q_PROPERTY(LogoutScreenPlus::ScreenChoice::Reason reason READ reason NOTIFY changed)
    Q_PROPERTY(QString detail READ detail NOTIFY changed)

public:
    explicit ScreenStatus(QObject *parent = nullptr);

    ScreenChoice::Reason reason() const;
    QString detail() const;

    void refresh(const Installation &installation);

Q_SIGNALS:
    void changed();

private:
    Choice m_choice;
};
}
