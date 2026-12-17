// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#include "testgreeter.h"

#include "greeterinterface.h"

#include <QQmlContext>
#include <QQmlPropertyMap>

#include <algorithm>
#include <string>

namespace LogoutScreenPlus::TestGreeter
{
namespace Context = GreeterInterface::Context;

static QString toQString(std::string_view text)
{
    return QString::fromUtf8(text.data(), qsizetype(text.size()));
}

void setValue(QQmlContext *context, std::string_view name, const QVariant &value)
{
    if (!std::ranges::any_of(Context::contextProperties, [name](const auto &property) {
            return property.name == name;
        })) {
        qFatal("%s is not in greeterinterface.h", std::string(name).c_str());
    }
    context->setContextProperty(toQString(name), value);
}

void setMapValue(QQmlContext *context, std::string_view map, std::string_view key, const QVariant &value)
{
    if (!std::ranges::any_of(Context::mapKeys, [map, key](const auto &mapKey) {
            return mapKey.map == map && mapKey.key == key;
        })) {
        qFatal("%s.%s is not in greeterinterface.h", std::string(map).c_str(), std::string(key).c_str());
    }
    auto *properties = qobject_cast<QQmlPropertyMap *>(context->contextProperty(toQString(map)).value<QObject *>());
    if (!properties) {
        qFatal("the fake greeter has not supplied %s", std::string(map).c_str());
    }
    properties->insert(toQString(key), value);
}
}
