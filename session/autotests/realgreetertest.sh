#!/bin/sh
# SPDX-FileCopyrightText: 2026 GateIron, LLC
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Plasma's own logout greeter, started by a private session bus as the
# session starts it, offscreen. With a passing verdict it shows this
# screen, its plugin loaded and no QML warning; with a failing verdict, or
# Plasma's screen chosen, Plasma's; with the screen's module broken, the
# greeter falls back to Plasma's screen by itself.
set -eu

# Which screen the greeter loaded, from the import trace of each Logout.qml.
traced() {
    grep -F "$1" "$work/err" | grep -q 'Logout.qml'
}

# On the private bus: ask for the logout screen, wait until the case's end
# (this screen's plugin loaded, or Plasma's screen traced) and the greeter
# has said all it will at startup, or for 15 s; keep what the greeter
# process holds, then end it. A warning from a timer later on is for the
# screen's own tests.
if [ "$1" = --bus ]; then
    work=$2 expect=$3 plugin=$4 ours=$5 plasmas=$6
    dbus-send --session --print-reply --reply-timeout=30000 --dest=org.kde.LogoutPrompt /LogoutPrompt \
        org.kde.LogoutPrompt.promptAll >/dev/null
    pid=$(dbus-send --session --print-reply --dest=org.freedesktop.DBus / \
        org.freedesktop.DBus.GetConnectionUnixProcessID string:org.kde.LogoutPrompt | sed -n 's/.*uint32 //p')
    [ -n "$pid" ] || exit 1
    status=1 tries=0 quiet=0 size=
    while [ "$tries" -lt 150 ]; do
        if [ "$expect" = ours ]; then
            grep -qF "$plugin" "/proc/$pid/maps" && traced "$ours" && ended=yes || ended=
        else
            traced "$plasmas" && ended=yes || ended=
        fi
        last=$size
        size=$(wc -c <"$work/err")
        if [ -n "$ended" ] && [ "$size" = "$last" ]; then
            quiet=$((quiet + 1))
        else
            quiet=0
        fi
        if [ "$quiet" -ge 5 ]; then
            status=0
            break
        fi
        tries=$((tries + 1))
        sleep 0.1
    done
    cp "/proc/$pid/maps" "$work/maps"
    tr '\0' '\n' <"/proc/$pid/environ" >"$work/environ"
    kill "$pid"
    exit "$status"
fi

dir=$1
package=$2
version=$3
plasma_service=$4
qml=$5
plugin=$6

for tool in dbus-run-session dbus-send; do
    if ! command -v "$tool" >/dev/null; then
        echo "FAIL: no $tool"
        exit 1
    fi
done
greeter=$(sed -n 's/^Exec=[[:space:]]*\([^[:space:]]*\).*/\1/p' "$plasma_service" | head -n 1)
if [ ! -x "$greeter" ]; then
    echo "FAIL: no greeter in $plasma_service"
    exit 1
fi
greeter_sha256=$(sha256sum "$greeter")
greeter_sha256=${greeter_sha256%% *}

work=$(mktemp -d)
trap 'rm -rf "$work"; rm -f "$dir/verdict"' EXIT
chmod +x "$dir/greeter"
# Method calls reach the bus and the greeter only, so nothing else is
# started: the desktop portal, which Qt asks for settings, had its document
# portal mount a FUSE filesystem in the runtime folder.
printf '%s\n' '<!DOCTYPE busconfig PUBLIC "-//freedesktop//DTD D-Bus Bus Configuration 1.0//EN" "http://www.freedesktop.org/standards/dbus/1.0/busconfig.dtd">' \
    '<busconfig><type>session</type><listen>unix:tmpdir=/tmp</listen><standard_session_servicedirs/>' \
    '<policy context="default"><allow own="*"/><allow send_destination="*"/><allow receive_sender="*"/>' \
    '<deny send_type="method_call"/>' \
    '<allow send_type="method_call" send_destination="org.freedesktop.DBus"/>' \
    '<allow send_type="method_call" send_destination="org.kde.LogoutPrompt"/></policy></busconfig>' \
    >"$work/bus.conf"
# A module that no longer compiles against the greeter, as an API change
# in Plasma would leave it. (A missing plugin would not do: Qt goes on to
# the next import path.)
broken=$work/broken/com/gateiron/logoutscreenplus
mkdir -p "$broken"
printf 'module com.gateiron.logoutscreenplus\nContextGreeterScreen 1.0 ContextGreeterScreen.qml\n' >"$broken/qmldir"
printf 'import QtQuick\nItem { noSuchProperty: 1 }\n' >"$broken/ContextGreeterScreen.qml"

ours=$dir/share/plasma/shells/$package/contents/logout/Logout.qml
plasmas=/plasma/shells/org.kde.plasma.desktop/contents/logout/Logout.qml

# Each case starts from an account with nothing set and a passing verdict.
setup() {
    rm -rf "${work:?}/home" "${work:?}/run" "$work/err" "$work/maps" "$work/environ"
    mkdir -p "$work/home/.config/environment.d" "$work/run"
    chmod 700 "$work/run"
    cp "$dir/99-logout-screen-plus.conf" "$work/home/.config/environment.d/"
    printf 'result=pass\ngreeter=%s\ngreeter_sha256=%s\nversion=%s\nchecked=2026-12-17T00:00:00Z\n' \
        "$greeter" "$greeter_sha256" "$version" >"$dir/verdict"
    import_path=$qml
}

# expected (ours or plasmas). The bus gets the XDG_DATA_DIRS environment.d
# gives the account's session, and searches its service folders in that
# order. The screen's folder stands in for /usr/share, where it is
# installed.
run() {
    data_dirs=$(env -i HOME="$work/home" XDG_CONFIG_HOME="$work/home/.config" XDG_DATA_DIRS="$dir/share:/usr/local/share:/usr/share" \
        /usr/lib/systemd/user-environment-generators/30-systemd-environment-d-generator |
        sed -n 's/^XDG_DATA_DIRS=//p')
    env -i PATH="$PATH" LANG=C.UTF-8 HOME="$work/home" XDG_CONFIG_HOME="$work/home/.config" \
        XDG_DATA_HOME="$work/home/.local/share" XDG_CACHE_HOME="$work/home/.cache" \
        XDG_RUNTIME_DIR="$work/run" XDG_DATA_DIRS="$data_dirs" QML_IMPORT_PATH="$import_path" \
        QT_QPA_PLATFORM=offscreen QT_FORCE_STDERR_LOGGING=1 QT_LOGGING_RULES='qt.qml.import.debug=true' \
        timeout 60 dbus-run-session --config-file="$work/bus.conf" -- \
        sh "$0" --bus "$work" "$1" "$plugin" "$ours" "$plasmas" >/dev/null 2>"$work/err" ||
        true
}

failures=0
fail() {
    echo "FAIL: $case: $1"
    failures=$((failures + 1))
}

# Whether the greeter started and loaded a screen at all.
started() {
    if [ ! -e "$work/maps" ] || ! grep -q 'contents/logout/Logout.qml' "$work/err"; then
        fail "no screen loaded; $(grep -v '^qt.qml.import' "$work/err" | tail -n 30)"
        return 1
    fi
}

expect_ours() {
    run ours
    before=$failures
    started || return 0
    grep -qxF "PLASMA_DEFAULT_SHELL=$package" "$work/environ" || fail "the greeter was not started through the launcher"
    traced "$ours" || fail "the greeter did not load this screen"
    grep -qF "$plugin" "$work/maps" || fail "the screen's plugin is not loaded"
    ! traced "$plasmas" || fail "the greeter loaded Plasma's screen too"
    if grep -E '\.qml:[0-9]+|Trying default theme' "$work/err"; then
        fail "QML warnings"
    fi
    [ "$failures" -ne "$before" ] || echo "PASS: $case"
}

# reason: what the launcher logs as why
expect_plasmas() {
    run plasmas
    before=$failures
    started || return 0
    traced "$plasmas" || fail "the greeter did not load Plasma's screen"
    ! grep -qF "$plugin" "$work/maps" || fail "the screen's plugin is loaded"
    case $1 in
    fallback)
        grep -qxF "PLASMA_DEFAULT_SHELL=$package" "$work/environ" || fail "the launcher did not choose this screen"
        grep -q 'Trying default theme' "$work/err" || fail "not the greeter's own fallback"
        ;;
    *)
        ! grep -q '^PLASMA_DEFAULT_SHELL=' "$work/environ" || fail "the launcher chose this screen"
        grep -qF "logout-screen-plus: Plasma's own screen: $1" "$work/err" || fail "not logged as \"$1\""
        ;;
    esac
    [ "$failures" -ne "$before" ] || echo "PASS: $case"
}

case="a passing verdict: this screen"
setup
expect_ours

case="a failing verdict: Plasma's screen"
setup
printf 'result=fail\ngreeter=%s\ngreeter_sha256=%s\nversion=%s\nchecked=2026-12-17T00:00:00Z\nreason=test\n' \
    "$greeter" "$greeter_sha256" "$version" >"$dir/verdict"
expect_plasmas "the compatibility check failed"

case="Plasma's screen chosen in the settings"
setup
printf '[General]\nUsePlasmaScreen=true\n' >"$work/home/.config/logoutscreenplusrc"
expect_plasmas "Plasma's own screen is chosen in the settings"

case="the screen's module broken: the greeter's own fallback"
setup
import_path=$work/broken:$qml
expect_plasmas fallback

[ "$failures" -eq 0 ]
