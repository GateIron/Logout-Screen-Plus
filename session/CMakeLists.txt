# SPDX-FileCopyrightText: 2026 GateIron, LLC
# SPDX-License-Identifier: GPL-2.0-or-later

# The session bus starts the logout greeter through the launcher, whose
# service file it finds first because environment.d puts XDG_FOLDER first in
# XDG_DATA_DIRS.
set(XDG_FOLDER "${KDE_INSTALL_FULL_DATADIR}/logout-screen-plus/xdg")
set(LAUNCHER "${KDE_INSTALL_FULL_LIBEXECDIR}/logout-screen-plus/greeter")
set(VERDICT_FILE "${VERDICT_DIR}/verdict")
set(PLASMA_SERVICE_FILE "${PLASMA_DBUS_SERVICE_DIR}/org.kde.LogoutPrompt.service")
# Where Plasma's builds put the greeter (lib on Arch, lib/libexec by ECM's
# default), for the launcher to look in when Plasma's service file does not
# name it.
set(GREETER_FOLDERS "/usr/lib /usr/libexec /usr/lib/libexec")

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
