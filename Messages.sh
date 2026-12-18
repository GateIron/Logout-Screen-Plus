#!/bin/sh
# SPDX-FileCopyrightText: 2026 GateIron, LLC
# SPDX-License-Identifier: GPL-2.0-or-later
#
# KDE's translation scripts run this, with XGETTEXT and podir set, to make
# the template of this project's own catalog, logoutscreenplus.
#
# The screen borrows Plasma's own words wherever Plasma has the action,
# through Translation.plasmaDomain (Messages.qml's plasma). Plasma
# translates those; xgettext takes every i18nd call whatever its catalog, so
# they are renamed in a copy first, where it does not see them.
set -eu
: "${XGETTEXT:?KDE translation scripts set it}" "${podir:?KDE translation scripts set it}"
copy=$(mktemp -d)
trap 'rm -rf "$copy"' EXIT
find src kcm \( -name '*.qml' -o -name '*.cpp' \) -exec cp --parents {} "$copy" \;
find "$copy" -name '*.qml' -exec sed -i -E 's/\b(i18nd[a-z]*)\((Translation\.plasmaDomain|plasma),/borrowed_\1(\2,/g' {} +
# Split on purpose: XGETTEXT is a command with its options, and no file
# here has a space in its name.
# shellcheck disable=SC2046,SC2086
(cd "$copy" && $XGETTEXT $(find src kcm -name '*.qml' -o -name '*.cpp' | sort) -o "$podir/logoutscreenplus.pot")
