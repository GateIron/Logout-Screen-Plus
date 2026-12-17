// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "screenstatus.h"
#include "settings.h"

#include <KQuickManagedConfigModule>

namespace LogoutScreenPlus
{

class Kcm : public KQuickManagedConfigModule
{
    Q_OBJECT
    Q_PROPERTY(LogoutScreenPlus::Settings *settings READ settings CONSTANT)
    Q_PROPERTY(uint countdownMaximum READ countdownMaximum CONSTANT)
    Q_PROPERTY(LogoutScreenPlus::ScreenStatus *screenStatus READ screenStatus CONSTANT)

public:
    Kcm(QObject *parent, const KPluginMetaData &metaData);

    Settings *settings() const;
    uint countdownMaximum() const;
    ScreenStatus *screenStatus() const;

    void save() override;

private:
    Settings *const m_settings;
    ScreenStatus *const m_screenStatus;
};
}
