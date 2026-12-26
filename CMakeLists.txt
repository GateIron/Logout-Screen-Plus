# SPDX-FileCopyrightText: 2026 GateIron, LLC
# SPDX-License-Identifier: GPL-2.0-or-later

cmake_minimum_required(VERSION 3.16)

project(logout-screen-plus VERSION 0.8.1)

# Plasma 6.8's own minimums
set(PROJECT_DEP_VERSION "6.8.0")
set(QT_MIN_VERSION "6.11.0")
set(KF6_MIN_VERSION "6.30.0")

include(FeatureSummary)

# ecm_finalize_qml_module() installs a module's qmltypes, a byproduct of
# Qt's type registration that CMake 4.5's install_prep/ targets cannot
# prepare with the Makefile generators, and each install says so. Nothing
# here uses those targets; leave them out until ECM names the producer.
set(CMAKE_SKIP_INSTALL_PREP_TARGETS ON)

find_package(ECM ${KF6_MIN_VERSION} REQUIRED NO_MODULE)
set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH})

include(KDEInstallDirs)
include(KDECMakeSettings)
include(KDECompilerSettings NO_POLICY_SCOPE)
include(KDEClangFormat)
include(KDEGitCommitHooks)
include(ECMDeprecationSettings)
include(ECMFindQmlModule)
include(ECMQmlModule)
include(GenerateExportHeader)

find_package(Qt6 ${QT_MIN_VERSION} CONFIG REQUIRED COMPONENTS Core DBus Qml Quick)
find_package(KF6 ${KF6_MIN_VERSION} REQUIRED COMPONENTS Config CoreAddons I18n KCMUtils KIO Package Service)
find_package(Plasma ${PROJECT_DEP_VERSION} REQUIRED)

ecm_find_qmlmodule(org.kde.coreaddons REQUIRED)
ecm_find_qmlmodule(org.kde.kcmutils REQUIRED)
ecm_find_qmlmodule(org.kde.kirigami REQUIRED)
ecm_find_qmlmodule(org.kde.plasma.private.sessions REQUIRED)

ecm_set_disabled_deprecation_versions(
    QT ${QT_MIN_VERSION}
    KF ${KF6_MIN_VERSION}
)

set(SHELL_PACKAGE_ID "com.gateiron.logoutscreenplus")
# Where the compatibility check records its verdict for the greeter launcher
set(VERDICT_DIR "${KDE_INSTALL_FULL_LOCALSTATEDIR}/lib/logout-screen-plus")
# Where Plasma's own org.kde.LogoutPrompt.service is: the session bus's
# folder, wherever this project is installed.
find_package(PkgConfig)
if(PKG_CONFIG_FOUND)
    pkg_get_variable(DBUS_SESSION_BUS_SERVICES_DIR dbus-1 session_bus_services_dir)
endif()
if(NOT DBUS_SESSION_BUS_SERVICES_DIR)
    set(DBUS_SESSION_BUS_SERVICES_DIR "${KDE_INSTALL_FULL_DBUSSERVICEDIR}")
endif()
set(PLASMA_DBUS_SERVICE_DIR "${DBUS_SESSION_BUS_SERVICES_DIR}" CACHE PATH "Where Plasma installs org.kde.LogoutPrompt.service")
# Where Plasma's builds put the greeter (lib on Arch, lib/libexec by ECM's
# default), for when Plasma's service file does not name it.
set(GREETER_FOLDERS "/usr/lib /usr/libexec /usr/lib/libexec")
set(PLASMA_SERVICE_FILE "${PLASMA_DBUS_SERVICE_DIR}/org.kde.LogoutPrompt.service")
set(INSTALLED_PACKAGE "${KDE_INSTALL_FULL_DATADIR}/plasma/shells/${SHELL_PACKAGE_ID}")
# The folder environment.d puts first in XDG_DATA_DIRS, holding the session
# bus's service file for the greeter launcher.
set(SESSION_FOLDER "${KDE_INSTALL_FULL_DATADIR}/logout-screen-plus/xdg")
plasma_install_package(shell ${SHELL_PACKAGE_ID} shells shell)

add_subdirectory(src)
add_subdirectory(kcm)
add_subdirectory(check)
add_subdirectory(session)

# The catalog of this project's own words; Plasma's, which the screen
# borrows, Plasma translates. Messages.sh extracts them.
ki18n_install(po)

if(BUILD_TESTING)
    find_package(Qt6 ${QT_MIN_VERSION} CONFIG REQUIRED COMPONENTS Test)
    add_subdirectory(autotests)
endif()

file(GLOB_RECURSE ALL_CLANG_FORMAT_SOURCE_FILES *.cpp *.h)
kde_clang_format(${ALL_CLANG_FORMAT_SOURCE_FILES})
kde_configure_git_pre_commit_hook(CHECKS CLANG_FORMAT)

feature_summary(WHAT ALL FATAL_ON_MISSING_REQUIRED_PACKAGES)
