// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#include "kcm.h"

#include "installedpaths.h"
#include "kcmdata.h"

#include <KPluginFactory>

K_PLUGIN_FACTORY_WITH_JSON(KcmFactory, "kcm_logoutscreenplus.json", registerPlugin<LogoutScreenPlus::Kcm>(); registerPlugin<LogoutScreenPlus::KcmData>();)

namespace LogoutScreenPlus
{
Kcm::Kcm(QObject *parent, const KPluginMetaData &metaData)
    : KQuickManagedConfigModule(parent, metaData)
    , m_settings(new Settings(this))
    , m_screenStatus(new ScreenStatus(this))
{
    setButtons(Apply | Default);
    m_screenStatus->refresh(installedPaths());
}

Settings *Kcm::settings() const
{
    return m_settings;
}

uint Kcm::countdownMaximum() const
{
    return m_settings->countdownItem()->maxValue().toUInt();
}

ScreenStatus *Kcm::screenStatus() const
{
    return m_screenStatus;
}

void Kcm::save()
{
    KQuickManagedConfigModule::save();
    m_screenStatus->refresh(installedPaths());
}
}

#include "kcm.moc"
