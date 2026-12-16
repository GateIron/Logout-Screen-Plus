// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <array>
#include <string_view>

/*
    Everything the logout screen takes from Plasma's logout greeter. This is
    the only list of it: the compatibility check looks for each name in the
    greeter's binary, and the fake greeter (fakegreeter.h) supplies exactly
    these to the screen in the check and in the screen's tests.

    Context is the greeter of plasma-workspace 6.8.4 (logout-greeter/
    shutdowndlg.cpp), which hands the screen context properties. A greeter
    that hands it the same through QML imports instead (plasma-workspace
    MR !7497, not merged) has none of these names, fails the check, and gets
    Plasma's own screen; supporting it means a second namespace beside
    Context, and a screen that works with it.

    Left out on purpose: bootManager, choose and rebootOptions, which the
    greeter still sets but marks for removal ("TODO KF6 remove") and which
    the screen does not use.
*/
namespace LogoutScreenPlus::GreeterInterface
{
using namespace std::string_view_literals;

enum class Type {
    Bool,
    Int,
    String,
    Map,
};

namespace Context
{

// Set with setContextProperty(QStringLiteral(...)), so the binary holds the
// name as UTF-16LE.
struct ContextProperty {
    std::string_view name;
    Type type;
};

inline constexpr std::array contextProperties{
    ContextProperty{"maysd"sv, Type::Bool},
    ContextProperty{"sdtype"sv, Type::Int},
    ContextProperty{"ShutdownType"sv, Type::Map},
    ContextProperty{"spdMethods"sv, Type::Map},
    ContextProperty{"canLogout"sv, Type::Bool},
    ContextProperty{"rebootToFirmwareSetup"sv, Type::Bool},
    ContextProperty{"isUefi"sv, Type::Bool},
    ContextProperty{"rebootToBootLoaderMenu"sv, Type::Bool},
    ContextProperty{"rebootToBootLoaderEntry"sv, Type::String},
    ContextProperty{"softwareUpdatePending"sv, Type::Bool},
};

// Keys of the two maps above, inserted with QStringLiteral too. An Int key
// carries its value, which is KWorkSpace::ShutdownType's.
struct MapKey {
    std::string_view map;
    std::string_view key;
    Type type;
    int value = 0;
};

inline constexpr std::array mapKeys{
    MapKey{"ShutdownType"sv, "ShutdownTypeDefault"sv, Type::Int, -1},
    MapKey{"ShutdownType"sv, "ShutdownTypeNone"sv, Type::Int, 0},
    MapKey{"ShutdownType"sv, "ShutdownTypeReboot"sv, Type::Int, 1},
    MapKey{"ShutdownType"sv, "ShutdownTypeHalt"sv, Type::Int, 2},
    MapKey{"ShutdownType"sv, "ShutdownTypeLogout"sv, Type::Int, 3},
    MapKey{"spdMethods"sv, "StandbyState"sv, Type::Bool},
    MapKey{"spdMethods"sv, "SuspendState"sv, Type::Bool},
    MapKey{"spdMethods"sv, "HibernateState"sv, Type::Bool},
};

// Signals the screen's root object must have, which the greeter connects
// with SIGNAL(...), so the binary holds each signature as UTF-8.
inline constexpr std::array signalSignatures{
    "logoutRequested()"sv,
    "haltRequested()"sv,
    "haltUpdateRequested()"sv,
    "suspendRequested(int)"sv,
    "rebootRequested()"sv,
    "rebootRequested2(int)"sv,
    "rebootUpdateRequested()"sv,
    "cancelRequested()"sv,
    "lockScreenRequested()"sv,
    "cancelSoftwareUpdateRequested()"sv,
};
}
}
