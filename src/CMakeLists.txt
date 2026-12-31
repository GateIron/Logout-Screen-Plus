# SPDX-FileCopyrightText: 2026 GateIron, LLC
# SPDX-License-Identifier: GPL-2.0-or-later

add_subdirectory(core)

# Shared, not static: the QML plugin and the KCM must use one copy of the types in one process.
add_library(LogoutScreenPlus SHARED)
set_target_properties(LogoutScreenPlus PROPERTIES
    # Named private: only this package's own plugin and settings page use it,
    # so its name carries no release number, which would change the package's
    # list of files with every release.
    OUTPUT_NAME logoutscreenplusprivate
    SOVERSION 0
)

# NO_CACHEGEN: QML compiled into the library calls private Qt functions, which
# change with every Qt version.
ecm_add_qml_module(LogoutScreenPlus
    URI com.gateiron.logoutscreenplus
    GENERATE_PLUGIN_SOURCE
    NO_CACHEGEN
)

generate_export_header(LogoutScreenPlus BASE_NAME logoutscreenplus)
kconfig_add_kcfg_files(LogoutScreenPlus settings.kcfgc GENERATE_MOC)
# The catalog Translation.qml names, for the messages from C++.
target_compile_definitions(LogoutScreenPlus PRIVATE TRANSLATION_DOMAIN="logoutscreenplus")
target_sources(LogoutScreenPlus PRIVATE
    controlsowner.cpp
    controlsowner.h
    enums.h
    inhibitors.cpp
    inhibitors.h
    login1.h
    screenchoiceforeign.h
    screenstatus.cpp
    screenstatus.h
    systemactions.cpp
    systemactions.h
)
target_include_directories(LogoutScreenPlus PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/core>
)
target_link_libraries(LogoutScreenPlus
    PUBLIC Qt::Qml KF6::ConfigCore
    PRIVATE Qt::DBus Qt::Quick KF6::CoreAddons KF6::I18n KF6::KIOGui KF6::Service LogoutScreenPlusChoice
)

set_source_files_properties(Translation.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
ecm_target_qml_sources(LogoutScreenPlus SOURCES
    ActionButton.qml
    ActionModel.qml
    CachyOSInspired.qml
    CancelRow.qml
    ContextGreeterScreen.qml
    Controls.qml
    FirmwareAction.qml
    FocusFrame.qml
    Greeter.qml
    LogoutScreen.qml
    Messages.qml
    Platform.qml
    PowerRow.qml
    PowerTile.qml
    SessionActions.qml
    SideBySide.qml
    Translation.qml
    UserName.qml
    WindowsInspired.qml
)

ecm_finalize_qml_module(LogoutScreenPlus DESTINATION ${KDE_INSTALL_QMLDIR})

install(TARGETS LogoutScreenPlus ${KDE_INSTALL_TARGETS_DEFAULT_ARGS} LIBRARY NAMELINK_SKIP)
install(FILES logoutscreenplus.kcfg DESTINATION ${KDE_INSTALL_KCFGDIR})
