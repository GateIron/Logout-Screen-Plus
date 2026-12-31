// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "installation.h"

namespace LogoutScreenPlus
{
// The greeter Plasma itself starts, from its own service file, not whichever
// comes first, which is this package's. Failing an executable
// ksmserver-logout-greeter there, as when an override starts it another way,
// the first in Plasma's greeter folders; empty if there is none.
QString plasmaGreeter(const Installation &installation);
}
