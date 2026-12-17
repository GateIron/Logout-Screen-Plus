// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QVariant>

#include <string_view>

class QQmlContext;

/*
    Changes one of the fake greeter's values after FakeGreeter::supply(), for
    a test that needs a machine other than "everything" or "nothing". Only
    names in greeterinterface.h are accepted.
*/
namespace LogoutScreenPlus::TestGreeter
{
void setValue(QQmlContext *context, std::string_view name, const QVariant &value);
void setMapValue(QQmlContext *context, std::string_view map, std::string_view key, const QVariant &value);
}
