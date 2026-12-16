// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "settings.h"

#include <KQuickManagedConfigModule>

namespace LogoutScreenPlus
{

class Kcm : public KQuickManagedConfigModule
{
    Q_OBJECT
    Q_PROPERTY(LogoutScreenPlus::Settings *settings READ settings CONSTANT)
    Q_PROPERTY(uint countdownMaximum READ countdownMaximum CONSTANT)
    Q_PROPERTY(QString shellOverride READ shellOverride CONSTANT)

public:
    Kcm(QObject *parent, const KPluginMetaData &metaData);

    Settings *settings() const;
    uint countdownMaximum() const;
    QString shellOverride() const;

private:
    Settings *const m_settings;
    const QString m_shellOverride;
};
}
