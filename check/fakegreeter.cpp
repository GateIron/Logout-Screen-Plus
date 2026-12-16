// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#include "fakegreeter.h"
#include "greeterinterface.h"

#include <kworkspace.h>

#include <QMetaObject>
#include <QQmlContext>
#include <QQmlPropertyMap>

using namespace Qt::StringLiterals;

namespace LogoutScreenPlus::FakeGreeter
{
namespace GI = GreeterInterface;

static_assert(GI::Context::mapKeys[0].value == KWorkSpace::ShutdownTypeDefault);
static_assert(GI::Context::mapKeys[1].value == KWorkSpace::ShutdownTypeNone);
static_assert(GI::Context::mapKeys[2].value == KWorkSpace::ShutdownTypeReboot);
static_assert(GI::Context::mapKeys[3].value == KWorkSpace::ShutdownTypeHalt);
static_assert(GI::Context::mapKeys[4].value == KWorkSpace::ShutdownTypeLogout);

static QString toQString(std::string_view text)
{
    return QString::fromUtf8(text.data(), qsizetype(text.size()));
}

// The value a Bool or String name has in this state.
static QVariant offeredValue(GI::Type type, const State &state)
{
    if (type == GI::Type::String) {
        return state.offered ? u"Example boot entry"_s : QString();
    }
    return state.offered;
}

QList<State> statesToCheck()
{
    return {
        {KWorkSpace::ShutdownTypeDefault, true},
        {KWorkSpace::ShutdownTypeNone, true},
        {KWorkSpace::ShutdownTypeReboot, true},
        {KWorkSpace::ShutdownTypeHalt, true},
        {KWorkSpace::ShutdownTypeDefault, false},
    };
}

void supply(QQmlContext *context, const State &state)
{
    for (const GI::Context::ContextProperty &property : GI::Context::contextProperties) {
        const QString name = toQString(property.name);
        switch (property.type) {
        case GI::Type::Int: // sdtype, the only one
            context->setContextProperty(name, state.sdtype);
            break;
        case GI::Type::Map: {
            auto *map = QQmlPropertyMap::create(context);
            for (const GI::Context::MapKey &key : GI::Context::mapKeys) {
                if (key.map == property.name) {
                    map->insert(toQString(key.key), key.type == GI::Type::Int ? QVariant(key.value) : offeredValue(key.type, state));
                }
            }
            context->setContextProperty(name, map);
            break;
        }
        default:
            context->setContextProperty(name, offeredValue(property.type, state));
        }
    }
}

QStringList missingSignals(const QObject *screen)
{
    QStringList missing;
    for (std::string_view signature : GI::Context::signalSignatures) {
        const QByteArray normalized = QMetaObject::normalizedSignature(QByteArray(signature.data(), qsizetype(signature.size())).constData());
        if (screen->metaObject()->indexOfSignal(normalized.constData()) < 0) {
            missing << toQString(signature);
        }
    }
    return missing;
}
}
