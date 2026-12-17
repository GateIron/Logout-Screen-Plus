// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#include "defaultaction.h"

#include "settings.h"

namespace LogoutScreenPlus
{
static bool shown(const Settings &settings, DefaultAction::Type action)
{
    switch (action) {
    case DefaultAction::LockOrSwitchUser:
        return settings.showLockOrSwitchUser();
    case DefaultAction::LogOut:
        return settings.showLogOut();
    case DefaultAction::Sleep:
        return settings.showSleep();
    case DefaultAction::Hibernate:
        return settings.showHibernate();
    case DefaultAction::Restart:
        return settings.showRestart();
    case DefaultAction::ShutDown:
        return settings.showShutDown();
    }
    return false;
}

DefaultAction::Type effectiveDefaultAction(const Settings &settings)
{
    const DefaultAction::Type saved = settings.defaultAction();
    if (shown(settings, saved)) {
        return saved;
    }
    for (const DefaultAction::Type action : {DefaultAction::LockOrSwitchUser,
                                             DefaultAction::LogOut,
                                             DefaultAction::Sleep,
                                             DefaultAction::Hibernate,
                                             DefaultAction::Restart,
                                             DefaultAction::ShutDown}) {
        if (shown(settings, action)) {
            return action;
        }
    }
    return saved;
}

Settings *EffectiveDefaultAction::settings() const
{
    return m_settings;
}

void EffectiveDefaultAction::setSettings(Settings *settings)
{
    if (m_settings == settings) {
        return;
    }
    if (m_settings) {
        disconnect(m_settings, nullptr, this, nullptr);
    }
    m_settings = settings;
    if (m_settings) {
        for (const auto signal : {&Settings::defaultActionChanged,
                                  &Settings::showLockOrSwitchUserChanged,
                                  &Settings::showLogOutChanged,
                                  &Settings::showSleepChanged,
                                  &Settings::showHibernateChanged,
                                  &Settings::showRestartChanged,
                                  &Settings::showShutDownChanged}) {
            connect(m_settings, signal, this, &EffectiveDefaultAction::update);
        }
    }
    Q_EMIT settingsChanged();
    update();
}

DefaultAction::Type EffectiveDefaultAction::value() const
{
    return m_value;
}

void EffectiveDefaultAction::update()
{
    const DefaultAction::Type value = m_settings ? effectiveDefaultAction(*m_settings) : DefaultAction::LockOrSwitchUser;
    if (m_value != value) {
        m_value = value;
        Q_EMIT valueChanged();
    }
}
}
