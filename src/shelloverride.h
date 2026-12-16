// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "logoutscreenplus_export.h"

#include <QString>

namespace LogoutScreenPlus
{
/// The desktop shell Plasma is set to use in place of its default, or an empty string.
/// The logout greeter takes it over PLASMA_DEFAULT_SHELL, so while it is set this screen is not used.
/// An entry in plasmarc counts too, though the greeter does not read it yet: our launcher follows this rule.
LOGOUTSCREENPLUS_EXPORT QString shellOverride();
}
