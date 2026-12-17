# SPDX-FileCopyrightText: 2026 GateIron, LLC
# SPDX-License-Identifier: GPL-2.0-or-later

include(ECMAddTests)

ecm_add_test(shellpackagetest.cpp
    LINK_LIBRARIES Qt::Test KF6::Package
)
target_compile_definitions(shellpackagetest PRIVATE SHELL_PACKAGE_ID="${SHELL_PACKAGE_ID}")

ecm_add_tests(verdicttest.cpp greetertest.cpp
    LINK_LIBRARIES Qt::Test LogoutScreenPlusCore
)

ecm_add_tests(settingstest.cpp shelloverridetest.cpp
    LINK_LIBRARIES Qt::Test LogoutScreenPlus
)

ecm_add_test(screenchoicetest.cpp
    LINK_LIBRARIES Qt::Test LogoutScreenPlus LogoutScreenPlusCore
)

ecm_add_test(systemactionstest.cpp
    LINK_LIBRARIES Qt::Test Qt::DBus LogoutScreenPlus KF6::Service
)

ecm_add_test(kcmtest.cpp
    LINK_LIBRARIES Qt::Test Qt::Quick KF6::CoreAddons KF6::KCMUtilsCore KF6::KCMUtilsQuick LogoutScreenPlus LogoutScreenPlusCore
)
target_compile_definitions(kcmtest PRIVATE KCM_PLUGIN="$<TARGET_FILE:kcm_logoutscreenplus>")
add_dependencies(kcmtest kcm_logoutscreenplus LogoutScreenPlusplugin)
set_tests_properties(kcmtest PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QML_IMPORT_PATH=${QT_QML_OUTPUT_DIRECTORY}")

add_subdirectory(screen)
