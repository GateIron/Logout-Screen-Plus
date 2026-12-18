# SPDX-FileCopyrightText: 2026 GateIron, LLC
# SPDX-License-Identifier: GPL-2.0-or-later

include(ECMAddTests)

find_package(Qt6 ${QT_MIN_VERSION} CONFIG REQUIRED COMPONENTS Test)

ecm_add_tests(namescantest.cpp screenloadtest.cpp
    LINK_LIBRARIES Qt::Test LogoutScreenPlusCheck
)
ecm_add_test(variantstest.cpp
    LINK_LIBRARIES Qt::Test LogoutScreenPlus
)
target_include_directories(variantstest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)

# Loading QML needs a platform; the tool sets it itself, the tests here. A
# fixture reads its settings through the screen's module, from the build.
set_tests_properties(screenloadtest PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QML_IMPORT_PATH=${QT_QML_OUTPUT_DIRECTORY}")

add_test(NAME recordtest COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/recordtest.sh $<TARGET_FILE:logout-screen-plus-check>)

# The whole tool, as the pacman hook runs it; skipped unless run as root.
add_test(NAME checktooltest COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/checktooltest.sh
    $<TARGET_FILE:logout-screen-plus-check> ${CMAKE_CURRENT_SOURCE_DIR}/data
)
set_tests_properties(checktooltest PROPERTIES SKIP_RETURN_CODE 77)
