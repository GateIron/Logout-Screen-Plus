# SPDX-FileCopyrightText: 2026 GateIron, LLC
# SPDX-License-Identifier: GPL-2.0-or-later

kcmutils_add_qml_kcm(kcm_logoutscreenplus SOURCES kcm.cpp kcm.h)

kcmutils_generate_module_data(kcm_logoutscreenplus
    MODULE_DATA_HEADER kcmdata.h
    MODULE_DATA_CLASS_NAME KcmData
    NAMESPACE LogoutScreenPlus
    SETTINGS_HEADERS settings.h
    SETTINGS_CLASSES Settings
)

target_link_libraries(kcm_logoutscreenplus PRIVATE
    LogoutScreenPlus
    LogoutScreenPlusInstalledPaths
    KF6::ConfigCore
    KF6::CoreAddons
    KF6::KCMUtilsCore
    KF6::KCMUtilsQuick
)
