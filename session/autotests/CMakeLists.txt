# SPDX-FileCopyrightText: 2026 GateIron, LLC
# SPDX-License-Identifier: GPL-2.0-or-later

# The whole chain on a private session bus: environment.d, the session
# bus's service folders, the launcher, the helper and the screen from this
# build, with Plasma's own greeter, service file and screen as installed.
# First, while Plasma's paths are still the installed ones.
set(TEST_DIR ${CMAKE_CURRENT_BINARY_DIR}/realgreetertest)
set(VERDICT_DIR ${TEST_DIR})
set(INSTALLED_PACKAGE ${TEST_DIR}/share/plasma/shells/${SHELL_PACKAGE_ID})
set(SESSION_FOLDER ${TEST_DIR}/xdg)
set(LAUNCHER ${TEST_DIR}/greeter)
set(CHOOSE ${TEST_DIR}/choose)

configure_file(${PROJECT_SOURCE_DIR}/src/core/installedpaths.h.in realgreeterpaths/installedpaths.h @ONLY)
add_executable(realgreetertest-choose ../choose.cpp)
target_include_directories(realgreetertest-choose PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/realgreeterpaths)
target_link_libraries(realgreetertest-choose PRIVATE LogoutScreenPlus LogoutScreenPlusCore)
set_target_properties(realgreetertest-choose PROPERTIES OUTPUT_NAME choose RUNTIME_OUTPUT_DIRECTORY ${TEST_DIR})

configure_file(../greeter.in ${LAUNCHER} @ONLY)
configure_file(../org.kde.LogoutPrompt.service.in ${SESSION_FOLDER}/dbus-1/services/org.kde.LogoutPrompt.service @ONLY)
configure_file(../99-logout-screen-plus.conf.in ${TEST_DIR}/99-logout-screen-plus.conf @ONLY)
foreach(file metadata.json contents/logout/Logout.qml)
    configure_file(${PROJECT_SOURCE_DIR}/shell/${file} ${INSTALLED_PACKAGE}/${file} COPYONLY)
endforeach()

add_test(NAME realgreetertest COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/realgreetertest.sh
    ${TEST_DIR} ${SHELL_PACKAGE_ID} ${PROJECT_VERSION} ${PLASMA_SERVICE_FILE}
    ${QT_QML_OUTPUT_DIRECTORY} $<TARGET_FILE:LogoutScreenPlusplugin>
)
set_tests_properties(realgreetertest PROPERTIES TIMEOUT 300)

# The launcher and the choice helper once more, with Plasma's service file,
# the greeter's folders, the verdict and the installed package in the
# test's folder instead of the system's.
set(TEST_DIR ${CMAKE_CURRENT_BINARY_DIR}/launchertest)
set(PLASMA_SERVICE_FILE ${TEST_DIR}/org.kde.LogoutPrompt.service)
set(GREETER_FOLDERS "${TEST_DIR}/folder1 ${TEST_DIR}")
set(VERDICT_DIR ${TEST_DIR})
set(INSTALLED_PACKAGE ${TEST_DIR}/share/plasma/shells/${SHELL_PACKAGE_ID})
set(CHOOSE ${TEST_DIR}/choose)

configure_file(${PROJECT_SOURCE_DIR}/src/core/installedpaths.h.in testpaths/installedpaths.h @ONLY)
add_executable(launchertest-choose ../choose.cpp)
target_include_directories(launchertest-choose PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/testpaths)
target_link_libraries(launchertest-choose PRIVATE LogoutScreenPlus LogoutScreenPlusCore)
set_target_properties(launchertest-choose PROPERTIES OUTPUT_NAME choose RUNTIME_OUTPUT_DIRECTORY ${TEST_DIR})

configure_file(../greeter.in ${TEST_DIR}/greeter @ONLY)

add_test(NAME launchertest COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/launchertest.sh ${TEST_DIR} ${SHELL_PACKAGE_ID} ${PROJECT_VERSION})
