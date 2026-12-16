#!/bin/sh
# SPDX-FileCopyrightText: 2026 GateIron, LLC
# SPDX-License-Identifier: GPL-2.0-or-later
#
# The whole tool as the pacman hook runs it: as root, against the installed
# Plasma greeter, loading the screen as nobody. Skipped unless run as root.
set -eu
tool=$1
data=$2

if [ "$(id -u)" != 0 ]; then
    echo "skipped: needs root to load the screen as nobody"
    exit 77
fi

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
# Somewhere nobody can read and run them, whoever owns the build.
cp "$tool" "$work/"
cp -R "$data/good" "$work/"
cp -R "$data/good" "$work/runtime-error"
sed -i 's/text: \[/text: [nameTheGreeterDropped, /' "$work/runtime-error/contents/logout/Logout.qml"
chmod -R a+rX "$work"
tool=$work/$(basename "$tool")

export QT_LOGGING_RULES='logoutscreenplus.check.debug=true' QT_FORCE_STDERR_LOGGING=1

"$tool" --record --verdict-dir "$work/pass" --package "$work/good" > "$work/out" 2> "$work/err"
grep -qx 'result=pass' "$work/pass/verdict"
grep -q "loading as uid $(id -u nobody)" "$work/err"

# A failed check is a recorded verdict, not a failed hook.
"$tool" --record --verdict-dir "$work/fail" --package "$work/runtime-error" > "$work/out" 2> "$work/err"
grep -qx 'result=fail' "$work/fail/verdict"
grep -q '^reason=.*nameTheGreeterDropped is not defined' "$work/fail/verdict"

echo "passed"
