// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#include "screenstatus.h"

namespace LogoutScreenPlus
{
ScreenStatus::ScreenStatus(QObject *parent)
    : QObject(parent)
{
}

ScreenChoice::Reason ScreenStatus::reason() const
{
    return m_choice.reason;
}

QString ScreenStatus::detail() const
{
    return m_choice.detail;
}

void ScreenStatus::refresh(const Installation &installation)
{
    m_choice = chooseScreen(installation);
    if (m_choice.reason == ScreenChoice::InUse && !startsInThisSession(installation)) {
        m_choice.reason = ScreenChoice::NotInSession;
    }
    Q_EMIT changed();
}
}
