# SPDX-FileCopyrightText: 2026 GateIron, LLC
# SPDX-License-Identifier: GPL-2.0-or-later

include(ECMQtDeclareLoggingCategory)

find_package(Qt6 ${QT_MIN_VERSION} CONFIG REQUIRED COMPONENTS Gui Qml Quick)
find_package(KF6 ${KF6_MIN_VERSION} REQUIRED COMPONENTS Config I18n Package)
find_package(PlasmaQuick ${PROJECT_DEP_VERSION} REQUIRED)
find_package(LibKWorkspace ${PROJECT_DEP_VERSION} REQUIRED)

# What the greeter gives the screen, and a fake greeter that gives it; the
# screen's own tests link this too.
add_library(LogoutScreenPlusFakeGreeter STATIC fakegreeter.cpp)
target_include_directories(LogoutScreenPlusFakeGreeter PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
# Only kworkspace.h's ShutdownType, to check the values against; linking the
# library would make it a dependency of everything that links this.
target_include_directories(LogoutScreenPlusFakeGreeter PRIVATE $<TARGET_PROPERTY:PW::KWorkspace,INTERFACE_INCLUDE_DIRECTORIES>)
target_link_libraries(LogoutScreenPlusFakeGreeter PUBLIC Qt::Qml)

add_library(LogoutScreenPlusCheck STATIC namescan.cpp screenload.cpp)
ecm_qt_declare_logging_category(LogoutScreenPlusCheck
    HEADER checkdebug.h
    IDENTIFIER LSP_CHECK
    CATEGORY_NAME logoutscreenplus.check
    DESCRIPTION "Logout Screen Plus compatibility check"
    EXPORT LOGOUTSCREENPLUS
)
ecm_qt_install_logging_categories(EXPORT LOGOUTSCREENPLUS FILE logout-screen-plus.categories DESTINATION ${KDE_INSTALL_LOGGINGCATEGORIESDIR})
target_link_libraries(LogoutScreenPlusCheck
    PUBLIC LogoutScreenPlusFakeGreeter LogoutScreenPlusCore Qt::Quick
    PRIVATE KF6::ConfigCore KF6::Package KF6::I18nQml Plasma::PlasmaQuick
)

add_executable(logout-screen-plus-check main.cpp)
target_link_libraries(logout-screen-plus-check PRIVATE LogoutScreenPlusCheck LogoutScreenPlusInstalled)
# The screen's enums as a header alone: the root process stays free of the
# screen's library and what it brings in, and nobody need be able to read it.
target_include_directories(logout-screen-plus-check PRIVATE $<TARGET_PROPERTY:LogoutScreenPlus,INTERFACE_INCLUDE_DIRECTORIES>)
install(TARGETS logout-screen-plus-check ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})

# The folder the check records its verdict in, owned by the package.
install(DIRECTORY DESTINATION ${VERDICT_DIR}
    DIRECTORY_PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE
)

# What the screen is built on. Installing or upgrading any of it discards
# the verdict before the transaction and checks again after it. Removing a
# file there needs no check: whatever the screen uses is a dependency of the
# package, which pacman will not remove from under it.
#
# alpm hook targets are paths in the package archives, from the root without
# the leading slash, matched with fnmatch() and no brace expansion, so each
# library is listed; '*' crosses '/', so the greeter matches wherever
# plasma-workspace's build put it (usr/lib on Arch, usr/lib/libexec by
# default).
string(REGEX REPLACE "^/" "" HOOK_CHECK "${KDE_INSTALL_FULL_BINDIR}/logout-screen-plus-check")
set(built_on
    "${KDE_INSTALL_FULL_QMLDIR}/*"
    "${KDE_INSTALL_FULL_DATADIR}/plasma/shells/${SHELL_PACKAGE_ID}/*"
    "${HOOK_CHECK}"
)
foreach(library Qt6Core Qt6Gui Qt6Qml Qt6Quick KF6Package PlasmaQuick)
    list(APPEND built_on "${KDE_INSTALL_FULL_LIBDIR}/lib${library}.so*")
endforeach()
set(HOOK_TARGETS "Target = usr/*/ksmserver-logout-greeter")
foreach(target IN LISTS built_on)
    string(REGEX REPLACE "^/" "" target "${target}")
    string(APPEND HOOK_TARGETS "\nTarget = ${target}")
endforeach()
foreach(hook logout-screen-plus logout-screen-plus-discard logout-screen-plus-remove)
    configure_file(${hook}.hook.in ${hook}.hook @ONLY)
    install(FILES ${CMAKE_CURRENT_BINARY_DIR}/${hook}.hook DESTINATION ${KDE_INSTALL_DATADIR}/libalpm/hooks)
endforeach()

if(BUILD_TESTING)
    add_subdirectory(autotests)
endif()
