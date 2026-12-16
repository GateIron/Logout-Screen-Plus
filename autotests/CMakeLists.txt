# SPDX-FileCopyrightText: 2026 GateIron, LLC
# SPDX-License-Identifier: GPL-2.0-or-later

include(ECMAddTests)

ecm_add_test(shellpackagetest.cpp
    LINK_LIBRARIES Qt::Test KF6::Package
)
target_compile_definitions(shellpackagetest PRIVATE SHELL_PACKAGE_ID="${SHELL_PACKAGE_ID}")
