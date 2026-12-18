# SPDX-FileCopyrightText: 2026 GateIron, LLC
# SPDX-License-Identifier: GPL-2.0-or-later

# The session bus starts the logout greeter through the launcher, whose
# service file it finds first because environment.d puts SESSION_FOLDER
# first in XDG_DATA_DIRS. The launcher asks the choice helper which screen.
set(LAUNCHER "${KDE_INSTALL_FULL_LIBEXECDIR}/logout-screen-plus/greeter")
set(CHOOSE "${KDE_INSTALL_FULL_LIBEXECDIR}/logout-screen-plus/choose")

add_executable(logout-screen-plus-choose choose.cpp)
set_target_properties(logout-screen-plus-choose PROPERTIES OUTPUT_NAME choose)
target_link_libraries(logout-screen-plus-choose PRIVATE LogoutScreenPlusChoice LogoutScreenPlusInstalledPaths)
install(TARGETS logout-screen-plus-choose DESTINATION ${KDE_INSTALL_LIBEXECDIR}/logout-screen-plus)

configure_file(greeter.in greeter @ONLY)
install(PROGRAMS ${CMAKE_CURRENT_BINARY_DIR}/greeter DESTINATION ${KDE_INSTALL_LIBEXECDIR}/logout-screen-plus)

configure_file(org.kde.LogoutPrompt.service.in org.kde.LogoutPrompt.service @ONLY)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/org.kde.LogoutPrompt.service DESTINATION ${KDE_INSTALL_DATADIR}/logout-screen-plus/xdg/dbus-1/services)

# systemd reads environment.d from lib/ under the prefix, also where
# libraries go in lib64.
configure_file(99-logout-screen-plus.conf.in 99-logout-screen-plus.conf @ONLY)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/99-logout-screen-plus.conf DESTINATION lib/environment.d)

if(BUILD_TESTING)
    add_subdirectory(autotests)
endif()
