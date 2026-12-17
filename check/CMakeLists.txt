# SPDX-FileCopyrightText: 2026 GateIron, LLC
# SPDX-License-Identifier: GPL-2.0-or-later

include(ECMQtDeclareLoggingCategory)

find_package(Qt6 ${QT_MIN_VERSION} CONFIG REQUIRED COMPONENTS Gui Qml Quick)
find_package(KF6 ${KF6_MIN_VERSION} REQUIRED COMPONENTS I18n Package)
find_package(PlasmaQuick ${PROJECT_DEP_VERSION} REQUIRED)
find_package(LibKWorkspace ${PROJECT_DEP_VERSION} REQUIRED)

# What the greeter gives the screen, and a fake greeter that gives it; the
# screen's own tests link this too.
add_library(logoutscreenplusgreeter STATIC fakegreeter.cpp)
target_include_directories(logoutscreenplusgreeter PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
# Only kworkspace.h's ShutdownType, to check the values against; linking the
# library would make it a dependency of everything that links this.
target_include_directories(logoutscreenplusgreeter PRIVATE $<TARGET_PROPERTY:PW::KWorkspace,INTERFACE_INCLUDE_DIRECTORIES>)
target_link_libraries(logoutscreenplusgreeter PUBLIC Qt::Qml)

add_library(logoutscreenpluscheck STATIC namescan.cpp screenload.cpp verdict.cpp)
ecm_qt_declare_logging_category(logoutscreenpluscheck
    HEADER checkdebug.h
    IDENTIFIER LSP_CHECK
    CATEGORY_NAME logoutscreenplus.check
    DESCRIPTION "Logout Screen Plus compatibility check"
    EXPORT LOGOUTSCREENPLUS
)
ecm_qt_install_logging_categories(EXPORT LOGOUTSCREENPLUS FILE logout-screen-plus.categories DESTINATION ${KDE_INSTALL_LOGGINGCATEGORIESDIR})
target_link_libraries(logoutscreenpluscheck
    PUBLIC logoutscreenplusgreeter Qt::Quick
    PRIVATE KF6::Package KF6::I18nQml Plasma::PlasmaQuick
)

add_executable(logout-screen-plus-check main.cpp)
target_link_libraries(logout-screen-plus-check PRIVATE logoutscreenpluscheck)
# The screen's enums as a header alone: the root process stays free of the
# screen's library and what it brings in, and nobody need be able to read it.
target_include_directories(logout-screen-plus-check PRIVATE $<TARGET_PROPERTY:LogoutScreenPlus,INTERFACE_INCLUDE_DIRECTORIES>)
target_compile_definitions(logout-screen-plus-check PRIVATE
    LSP_VERSION="${PROJECT_VERSION}"
    SHELL_PACKAGE_ID="${SHELL_PACKAGE_ID}"
    VERDICT_DIR="${VERDICT_DIR}"
    DBUS_SERVICE_DIR="${KDE_INSTALL_FULL_DBUSSERVICEDIR}"
)
install(TARGETS logout-screen-plus-check ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})

# The folder the check records its verdict in, owned by the package.
install(DIRECTORY DESTINATION ${VERDICT_DIR}
    DIRECTORY_PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE
)

# alpm hook targets are paths in the package archives: from the root, without
# the leading slash. alpm's fnmatch() lets '*' cross '/', so the greeter
# matches wherever plasma-workspace's build put it (usr/lib on Arch,
# usr/lib/libexec by default).
set(HOOK_GREETER "usr/*/ksmserver-logout-greeter")
set(HOOK_QMLDIR "${KDE_INSTALL_FULL_QMLDIR}")
set(HOOK_LIBDIR "${KDE_INSTALL_FULL_LIBDIR}")
set(HOOK_SHELL_PACKAGE "${KDE_INSTALL_FULL_DATADIR}/plasma/shells/${SHELL_PACKAGE_ID}")
set(HOOK_CHECK "${KDE_INSTALL_FULL_BINDIR}/logout-screen-plus-check")
foreach(path HOOK_QMLDIR HOOK_LIBDIR HOOK_SHELL_PACKAGE HOOK_CHECK)
    string(REGEX REPLACE "^/" "" ${path} "${${path}}")
endforeach()
foreach(hook logout-screen-plus logout-screen-plus-remove)
    configure_file(${hook}.hook.in ${hook}.hook @ONLY)
    install(FILES ${CMAKE_CURRENT_BINARY_DIR}/${hook}.hook DESTINATION ${KDE_INSTALL_DATADIR}/libalpm/hooks)
endforeach()

if(BUILD_TESTING)
    add_subdirectory(autotests)
endif()
