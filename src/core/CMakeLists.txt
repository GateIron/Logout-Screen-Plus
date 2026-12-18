# SPDX-FileCopyrightText: 2026 GateIron, LLC
# SPDX-License-Identifier: GPL-2.0-or-later

# The rules the compatibility check, the choice of screen and the settings
# page share. Static, so the check, which runs as root, can have them
# without the screen's library.
add_library(LogoutScreenPlusCore STATIC greeter.cpp greeter.h paths.h verdict.cpp verdict.h)
set_target_properties(LogoutScreenPlusCore PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(LogoutScreenPlusCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(LogoutScreenPlusCore PUBLIC Qt::Core)

# Which screen the greeter shows, for the launcher's helper, which runs
# under a one-second timeout: on its own, it needs neither Qt Quick nor
# KIO, as it would through the screen's library.
add_library(LogoutScreenPlusChoice STATIC screenchoice.cpp screenchoice.h shelloverride.cpp shelloverride.h)
set_target_properties(LogoutScreenPlusChoice PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(LogoutScreenPlusChoice PUBLIC LogoutScreenPlusCore PRIVATE KF6::ConfigCore KF6::Package)
# The screen's module registers its reasons for QML, which needs their metatypes.
qt_extract_metatypes(LogoutScreenPlusChoice)

# The installed paths, for the programs that use them; tests configure
# their own copy.
configure_file(installedpaths.h.in installed/installedpaths.h @ONLY)
add_library(LogoutScreenPlusInstalledPaths INTERFACE)
target_include_directories(LogoutScreenPlusInstalledPaths INTERFACE ${CMAKE_CURRENT_BINARY_DIR}/installed)
target_link_libraries(LogoutScreenPlusInstalledPaths INTERFACE LogoutScreenPlusCore)
