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

ecm_add_test(settingstest.cpp
    LINK_LIBRARIES Qt::Test LogoutScreenPlus LogoutScreenPlusChoice
)

ecm_add_test(screenchoicetest.cpp
    LINK_LIBRARIES Qt::Test LogoutScreenPlus LogoutScreenPlusChoice
)

ecm_add_test(shelloverridetest.cpp
    LINK_LIBRARIES Qt::Test KF6::ConfigCore LogoutScreenPlusChoice
)

ecm_add_test(systemactionstest.cpp
    LINK_LIBRARIES Qt::Test Qt::DBus LogoutScreenPlus KF6::Service
)

ecm_add_test(inhibitorstest.cpp
    LINK_LIBRARIES Qt::Test Qt::DBus LogoutScreenPlus
)

ecm_add_test(kcmtest.cpp
    LINK_LIBRARIES Qt::Test Qt::Quick KF6::CoreAddons KF6::KCMUtilsCore KF6::KCMUtilsQuick LogoutScreenPlus LogoutScreenPlusCore
)
target_compile_definitions(kcmtest PRIVATE KCM_PLUGIN="$<TARGET_FILE:kcm_logoutscreenplus>")
add_dependencies(kcmtest kcm_logoutscreenplus LogoutScreenPlusplugin)
set_tests_properties(kcmtest PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QML_IMPORT_PATH=${QT_QML_OUTPUT_DIRECTORY}")

# Against the catalogs of the Plasma installed here, from Plasma's prefix,
# not this project's.
add_test(NAME plasmastringstest COMMAND python3 -I ${CMAKE_CURRENT_SOURCE_DIR}/plasmastringstest.py /usr/share/locale
    ${PROJECT_SOURCE_DIR}/src ${PROJECT_SOURCE_DIR}/shell ${PROJECT_SOURCE_DIR}/kcm
)

add_subdirectory(screen)
