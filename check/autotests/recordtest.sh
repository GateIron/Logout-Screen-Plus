#!/bin/sh
# SPDX-FileCopyrightText: 2026 GateIron, LLC
# SPDX-License-Identifier: GPL-2.0-or-later
#
# A record that never finishes leaves no verdict, not the last pass: the
# old one goes before anything else, and a record killed on the way
# leaves none.
set -eu
tool=$1

work=$(mktemp -d)
pid=
trap '[ -z "$pid" ] || kill -9 "$pid" 2>/dev/null; rm -rf "$work"' EXIT
mkdir "$work/verdict"
printf 'result=pass\n' > "$work/verdict/verdict"
# A greeter that cannot be read until someone writes to it: the check
# waits there, as a check stopped by a full disk or a crash would.
mkfifo "$work/greeter"

"$tool" --record --scan-only --greeter "$work/greeter" --verdict-dir "$work/verdict" > /dev/null 2>&1 &
pid=$!
tries=0
while [ -e "$work/verdict/verdict" ]; do
    tries=$((tries + 1))
    if [ "$tries" -gt 100 ]; then
        echo "the old verdict was not removed"
        exit 1
    fi
    sleep 0.1
done
kill -9 "$pid"
wait "$pid" 2>/dev/null || true
pid=

if [ -e "$work/verdict/verdict" ]; then
    echo "a killed record left a verdict"
    exit 1
fi
echo "passed"
