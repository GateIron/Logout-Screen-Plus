# SPDX-FileCopyrightText: 2026 GateIron, LLC
# SPDX-License-Identifier: GPL-2.0-or-later

# The launcher once more, with the verdict, Plasma's service file, the
# greeter and the installed package in the test's folder instead of the
# system's.
set(TEST_DIR ${CMAKE_CURRENT_BINARY_DIR}/launchertest)
set(VERDICT_FILE ${TEST_DIR}/verdict)
set(PLASMA_SERVICE_FILE ${TEST_DIR}/org.kde.LogoutPrompt.service)
set(GREETER_FOLDERS "${TEST_DIR}/folder1 ${TEST_DIR}")
set(INSTALLED_PACKAGE ${TEST_DIR}/share/plasma/shells/${SHELL_PACKAGE_ID})
configure_file(../greeter.in ${TEST_DIR}/greeter @ONLY)

add_test(NAME launchertest COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/launchertest.sh ${TEST_DIR} ${SHELL_PACKAGE_ID} ${PROJECT_VERSION})
