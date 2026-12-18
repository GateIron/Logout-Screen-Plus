# SPDX-FileCopyrightText: 2026 GateIron, LLC
# SPDX-License-Identifier: GPL-2.0-or-later

find_package(Qt6 ${QT_MIN_VERSION} CONFIG REQUIRED COMPONENTS Gui QuickTest)
find_package(KF6 ${KF6_MIN_VERSION} REQUIRED COMPONENTS I18n)

set(screen_file "${PROJECT_SOURCE_DIR}/shell/contents/logout/Logout.qml")
set(platform_file "${CMAKE_CURRENT_SOURCE_DIR}/FakePlatform.qml")
# Two offscreen monitors, as the greeter can open one screen per monitor.
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/screens.json [=[{"screens": [
    {"name": "First", "x": 0, "y": 0, "width": 1920, "height": 1080, "logicalDpi": 96, "logicalBaseDpi": 96},
    {"name": "Second", "x": 1920, "y": 0, "width": 1280, "height": 800, "logicalDpi": 96, "logicalBaseDpi": 96}
]}]=])
set(screen_environment "QT_QPA_PLATFORM=offscreen:configfile=${CMAKE_CURRENT_BINARY_DIR}/screens.json;QML_IMPORT_PATH=${QT_QML_OUTPUT_DIRECTORY}")

add_library(screentestsupport STATIC testgreeter.cpp)
target_link_libraries(screentestsupport PUBLIC LogoutScreenPlusFakeGreeter Qt::Qml)

ecm_add_test(screentest.cpp tst_screen.qml
    TEST_NAME screentest
    LINK_LIBRARIES screentestsupport Qt::Gui Qt::QuickTest KF6::ConfigCore KF6::I18nQml
)
target_compile_definitions(screentest PRIVATE
    QUICK_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
    SCREEN_FILE="${screen_file}"
    PLATFORM_FILE="${platform_file}"
)
add_dependencies(screentest LogoutScreenPlus LogoutScreenPlusplugin)
set_tests_properties(screentest PROPERTIES ENVIRONMENT "${screen_environment}")

# Every layout at every size in LSP-2902's matrix; the renders are kept in
# renders/ beside the test, which CI publishes.
add_executable(screenrender screenrender.cpp)
target_link_libraries(screenrender PRIVATE screentestsupport Qt::Quick KF6::I18nQml)
target_compile_definitions(screenrender PRIVATE
    SCREEN_FILE="${screen_file}"
    PLATFORM_FILE="${platform_file}"
)
add_dependencies(screenrender LogoutScreenPlus LogoutScreenPlusplugin)
add_test(NAME screenrender COMMAND screenrender --out ${CMAKE_CURRENT_BINARY_DIR}/renders)
set_tests_properties(screenrender PROPERTIES ENVIRONMENT "QML_IMPORT_PATH=${QT_QML_OUTPUT_DIRECTORY}" TIMEOUT 600)
