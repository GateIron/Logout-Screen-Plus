// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QStringList>

class QObject;
class QQmlContext;

/*
    Stands in for ksmserver-logout-greeter: gives a logout screen what the
    greeter gives it (greeterinterface.h), with nothing behind it. Used by the
    compatibility check and by the screen's tests.
*/
namespace LogoutScreenPlus::FakeGreeter
{
// How the screen was opened, and whether the machine offers everything or
// nothing, so both sides of every binding get evaluated.
struct State {
    int sdtype = -1; // KWorkSpace::ShutdownTypeDefault: Ctrl+Alt+Del
    bool offered = true;
};

// The states the check loads the screen in: each way it can be opened with
// everything offered, then Ctrl+Alt+Del with nothing offered.
QList<State> statesToCheck();

void supply(QQmlContext *context, const State &state);

// The signals from greeterinterface.h that the screen's root object lacks.
QStringList missingSignals(const QObject *screen);
}
